#include <QInputDialog>
#include <QSqlQuery>
#include "ui/formvalidation.h"
#include "ui_pagestock.h"
#include "database/oracleconnection.h"
#include "stocklocationchoice.h"
#include <QSignalBlocker>

#include <QApplication>
#include <QSystemTrayIcon>
#include <QTimer>
#include <limits>
#include <numeric>
#include "ui/design.h"
#include "ui/invoice.h"
#include <QPainter>
#include <QFileDialog>
#include "stockwidget.h"
#include "inventoryfeatures.h"
#include "widgets/servicecurve.h"
#include "stockstatscurve.h"
#include <QTabWidget>
#include "stock.h"
#include "stockjournal.h"

#include <QAbstractItemView>
#include <QColor>
#include <QModelIndex>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QTableView>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QFont>
#include <algorithm>
#include <functional>

namespace {
const QString kPrimary = QStringLiteral("#397F8D");
const QString kPrimaryDark = QStringLiteral("#225A64");
const QString kInk = QStringLiteral("#263B42");
const QString kMuted = QStringLiteral("#71878D");
const QString kBorder = QStringLiteral("#D8E9EC");

QString prefixForCategory(const QString &category) {
    if (category == "Chiens") return "[CHIEN] ";
    if (category == "Chats") return "[CHAT] ";
    if (category == "Oiseaux") return "[OISEAU] ";
    if (category == "Poissons") return "[POISSON] ";
    if (category == "Rongeurs") return "[HAMSTER] ";
    if (category == "Matériel Clinique") return "[MATÉRIEL] ";
    return QString();
}

QString articleName(const QString &article) {
    const int endPrefix = article.indexOf("]");
    if (article.startsWith("[") && endPrefix >= 0) {
        return article.mid(endPrefix + 1).trimmed();
    }
    return article.trimmed();
}

QString searchable(QString text) {
    text=text.normalized(QString::NormalizationForm_D).toCaseFolded();
    QString result;
    for(const QChar c:text) if(c.category()!=QChar::Mark_NonSpacing) result+=c;
    return result;
}

QDialogButtonBox *actionBox(QDialogButtonBox::StandardButtons actions) {
    auto *box=new QDialogButtonBox(actions);
    for(auto *button:box->buttons()) {
        const auto standard=box->standardButton(button);
        button->setProperty("role",standard==QDialogButtonBox::Save || standard==QDialogButtonBox::Close?"primary":"normal");
    }
    return box;
}

namespace FV = FormValidation;

class ProductEditDialog : public QDialog {
public:
    ProductEditDialog(const StockRecord &source, const QString &title, const QVector<StockRecord> &items,
                      const QVector<StockLocation> &locations, int editingIndex, QWidget *parent)
        : QDialog(parent), record(source) {
        setWindowTitle(title); setObjectName("stockProductDialog");
        setModal(true);
        setMinimumWidth(470);


        QVBoxLayout *layout = new QVBoxLayout(this);
        QFormLayout *form = new QFormLayout;
        form->setSpacing(10);
        form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        categoryBox = new QComboBox;
        categoryBox->setEditable(OracleConnection::isOracle());
        categoryBox->addItems({"Chiens", "Chats", "Oiseaux", "Poissons", "Rongeurs", "Matériel Clinique"});
        if(!source.category.isEmpty() && categoryBox->findText(source.category)<0)categoryBox->addItem(source.category);
        categoryBox->setCurrentText(source.category);
        categoryBox->setObjectName("stockTypeArticle");

        articleEdit = new QLineEdit(OracleConnection::isOracle()?source.article:articleName(source.article));
        articleEdit->setPlaceholderText("Référence unique");
        nameEdit=new QLineEdit(source.nomArticle.isEmpty()?articleName(source.article):source.nomArticle);
        nameEdit->setObjectName("stockDesignation");nameEdit->setMaxLength(250);
        lotEdit = new QLineEdit(source.lot);
        lotEdit->setPlaceholderText("Référence du lot");

        weightSpin = new QDoubleSpinBox;
        weightSpin->setObjectName("stockLotWeight");
        weightSpin->setRange(0, 99999.99);
        weightSpin->setDecimals(3);
        weightSpin->setSpecialValueText("Non renseigné");
        weightSpin->setValue(source.lotWeightKg);
        quantitySpin = new QSpinBox;
        quantitySpin->setRange(0, 999999);
        quantitySpin->setValue(source.quantity);
        thresholdSpin = new QSpinBox;
        thresholdSpin->setRange(1, 999999);
        thresholdSpin->setValue(qMax(1, source.threshold));

        unitBox = new QComboBox(this);
        unitBox->setEditable(true);
        unitBox->addItems({"doses", "sacs", "flacons", "boîtes", "pipettes", "kg", "sprays", "sachets", "unités"});
        unitBox->setCurrentText(source.unit);

        expiryEdit = new QDateEdit(source.expiry.isValid() ? source.expiry : QDate::currentDate().addYears(1));
        expiryEdit->setCalendarPopup(true);
        expiryEdit->setDisplayFormat("dd/MM/yyyy");

        articleEdit->setObjectName("stockArticleName");
        lotEdit->setObjectName("stockLot");
        quantitySpin->setObjectName("stockAvailable");
        thresholdSpin->setObjectName("stockThreshold");
        expiryEdit->setObjectName("stockExpiry");
        const bool oracle = OracleConnection::isOracle();
        if (oracle) {
            auto *id = new QLineEdit(source.idArticle > 0 ? QString::number(source.idArticle) : "Automatique", this);
            id->setObjectName("stockIdArticle");
            id->setReadOnly(true);
            form->addRow("ID article", id);
        } else form->addRow("Catégorie", FV::choice(categoryBox));
        QSet<QString> usedReferences;
        for (int i = 0; i < items.size(); ++i)
            if (i != editingIndex) usedReferences.insert(items[i].article);
        auto *referenceCheck = FV::text(articleEdit, 250, true, [=](const QString &value) -> QString {
            const QString reference = oracle ? value : prefixForCategory(categoryBox->currentText()) + value;
            return usedReferences.contains(reference) ? QString("Cette référence article existe déjà.") : QString();
        });
        connect(categoryBox, &QComboBox::currentIndexChanged, referenceCheck, [referenceCheck] { referenceCheck->revalidate(); });
        form->addRow("Référence article (unique)", referenceCheck);
        form->addRow("Nom article", FV::text(nameEdit, 250, oracle));
        form->addRow("Lot", FV::text(lotEdit, 120, !oracle || editingIndex < 0 || !source.lot.isEmpty()));
        form->addRow("Poids du lot (kg)", weightSpin);
        if (oracle) {
            QSqlQuery column(OracleConnection::database());
            if (column.exec("SELECT data_scale FROM user_tab_columns WHERE table_name='STOCK' AND column_name='POIDS_LOT'")
                && column.next() && !column.value(0).isNull() && column.value(0).toInt() == 2) {
                auto *notice = new QLabel;
                notice->setObjectName("lotWeightPrecision");
                notice->setWordWrap(true);
                form->addRow("", notice);
                const auto updateNotice = [notice](double kg) {
                    const int grams = qRound(kg * 1000);
                    notice->setVisible(grams % 10 != 0);
                    notice->setText(tr("Oracle enregistrera %1 kg (deux décimales).")
                        .arg(QLocale().toString(((grams + 5) / 10) / 100.0, 'f', 2)));
                };
                connect(weightSpin, &QDoubleSpinBox::valueChanged, notice, updateNotice);
                updateNotice(weightSpin->value());
            }
        }
        form->addRow("Quantité disponible", FV::spin(quantitySpin, "Quantité attendue entre 0 et 999 999."));
        if (oracle) form->addRow("Type article", FV::bind(categoryBox, [box=categoryBox] {
            int size = box->currentText().trimmed().size();
            return size > 0 && size <= 100 ? FV::Field::valid() : FV::Field::invalid("Saisissez un type de 1 à 100 caractères.");
        }));
        else form->addRow("Unité", FV::choice(unitBox));
        if (oracle) unitBox->hide();
        form->addRow("Seuil minimum", FV::spin(thresholdSpin, "Seuil attendu entre 1 et 999 999."));
        form->addRow("Date d'échéance", FV::spin(expiryEdit, "Complétez la date d’échéance."));
        localBox = new QComboBox;
        localBox->setObjectName("stockLocal");
        populateStockLocations(localBox, locations, source.localId);
        if (oracle) form->addRow("Local", FV::choice(localBox, true));
        else form->addRow("Local", localBox);
        layout->addLayout(form);

        QDialogButtonBox *buttons = actionBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Save)->setText("Enregistrer");

        buttons->button(QDialogButtonBox::Cancel)->setText("Annuler");
        layout->addWidget(buttons);

        connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
            if (!FV::validate(this)) return;
            accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }

    StockRecord result() const {
        StockRecord updated = record;
        updated.category = categoryBox->currentText().trimmed();
        updated.article = (OracleConnection::isOracle()?QString():prefixForCategory(updated.category)) + articleEdit->text().trimmed();
        updated.nomArticle = nameEdit->text().trimmed();
        if(updated.nomArticle.isEmpty()) updated.nomArticle=articleEdit->text().trimmed();
        updated.lot = lotEdit->text().trimmed();
        updated.lotWeightKg = weightSpin->value();
        updated.quantity = quantitySpin->value();
        updated.unit = unitBox->currentText().trimmed();
        updated.threshold = thresholdSpin->value();
        updated.expiry = expiryEdit->date();
        updated.localId=localBox->currentData().toInt();
        return updated;
    }

private:
    StockRecord record;
    QComboBox *categoryBox = nullptr;
    QComboBox *localBox = nullptr;
    QLineEdit *articleEdit = nullptr;
    QLineEdit *nameEdit = nullptr;
    QLineEdit *lotEdit = nullptr;
    QDoubleSpinBox *weightSpin = nullptr;
    QSpinBox *quantitySpin = nullptr;
    QComboBox *unitBox = nullptr;
    QSpinBox *thresholdSpin = nullptr;
    QDateEdit *expiryEdit = nullptr;
};


}

StockWidget::StockWidget(QWidget *parent) : QWidget(parent), tableModel(new QStandardItemModel(this)) {
    setObjectName("StockView");
    if (!OracleConnection::isOracle()) loadDemoData();
    setupUi();
    alertTimer = new QTimer(this);
    alertTimer->setInterval(60000);
    connect(alertTimer, &QTimer::timeout, this, [this] {
        // A modal editor owns a snapshot of the inventory until it closes.
        if (OracleConnection::isOracle() && !QApplication::activeModalWidget()) loadOracle(true);
        else updateAlertNavigation();
    });
    connect(this, &StockWidget::systemAlertRequested, this, [this](const QString &message) {
        if (!QSystemTrayIcon::isSystemTrayAvailable() || !QSystemTrayIcon::supportsMessages()) return;
        if (!trayIcon) {
            trayIcon = new QSystemTrayIcon(QApplication::windowIcon(), this);
            trayIcon->setToolTip("ANIWORLD — Stock");
            connect(trayIcon, &QSystemTrayIcon::messageClicked, this, [this] {
                if (lastDesktopMessage.isEmpty() || !alertTimer->isActive()) return;
                QWidget *parent = QApplication::activeModalWidget();
                QDialog dialog(parent ? parent : this);
                dialog.setWindowTitle("Notification de stock");
                auto *layout = new QVBoxLayout(&dialog);
                auto *text = new QPlainTextEdit(lastDesktopMessage, &dialog);
                text->setReadOnly(true);
                layout->addWidget(text);
                auto *close = new QDialogButtonBox(QDialogButtonBox::Close);
                connect(close, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
                layout->addWidget(close);
                dialog.resize(720, 480);
                dialog.exec();
            });
        }
        lastDesktopMessage = message;
        trayIcon->show();
        QString title = QStringLiteral("ANIWORLD — Alerte de stock");
        const auto lines = message.split('\n');
        const auto article = std::find_if(lines.cbegin(), lines.cend(), [](const QString &line) {
            return line.startsWith("Article : ");
        });
        if (article != lines.cend()) title += " — " + article->mid(10);
        trayIcon->showMessage(title, message, QSystemTrayIcon::Warning);
    });
    // Oracle est lu par refresh(), appele par MainWindow a chaque ouverture de la page.
    refreshTable();
}

bool StockWidget::loadOracle(bool quiet) {
    QString error;
    QVector<StockRecord> loaded;
    QVector<StockLocation> rooms;
    qint64 revision = 0;
    if (Stock::afficher(&loaded, &revision, &error)) {
        if (quiet && m_storageReady && revision == m_revision) {
            updateAlertNavigation();
            return true;
        }
        if (Stock::locations(&rooms, &error)) {
            m_revision = revision;
            m_storageReady = true;
            items = loaded;
            setLocations(rooms);
            persistedItems = items;
            return true;
        }
    }
    if (!quiet) {
        m_storageReady = false;
        QMessageBox::critical(this, "Stock Oracle", error);
    }
    return false;
}
bool StockWidget::persistStock() {
    if(!OracleConnection::isOracle()) { setLocations(locations); return true; }
    QString error;
    if(!m_storageReady || !Stock::enregistrer(items,&m_revision,&error)) {
        items=persistedItems;refreshTable();
        QMessageBox::critical(this,"Stock non enregistré",error.isEmpty()?"Connexion indisponible. Actualisez le stock.":error);return false;
    }
    return loadOracle();
}

void StockWidget::loadDemoData() {
    auto add = [this](const QString &article, const QString &category, const QString &lot,
                      int qty, const QString &unit, int threshold, const QString &date) {
        StockRecord item;
        item.article = article;
        item.category = category;
        item.lot = lot;
        item.quantity = qty;
        item.unit = unit;
        item.threshold = threshold;
        item.expiry = QDate::fromString(date, "dd/MM/yyyy");
        items.append(item);
    };

    add("[CHIEN] Croquettes Royal Canin Adulte", "Chiens", "DOG-F-01", 15, "sacs", 5, "22/11/2027");
    add("[CHIEN] Shampooing Poils Longs", "Chiens", "DOG-S-02", 8, "flacons", 5, "10/05/2028");
    add("[CHIEN] Vaccin Rage/Parvovirose", "Chiens", "DOG-V-03", 2, "doses", 10, "15/10/2026");
    add("[CHIEN] Vermifuge comprimés (Dwa)", "Chiens", "DOG-M-04", 45, "boîtes", 15, "05/01/2028");

    add("[CHAT] Pâtée Saumon (Chat Stérilisé)", "Chats", "CAT-F-01", 24, "boîtes", 10, "30/08/2027");
    add("[CHAT] Shampooing Sec Mousse", "Chats", "CAT-S-02", 5, "flacons", 5, "14/02/2028");
    add("[CHAT] Vaccin Typhus/Coryza", "Chats", "CAT-V-03", 12, "doses", 10, "20/12/2026");
    add("[CHAT] Gouttes anti-puces (Dwa)", "Chats", "CAT-M-04", 3, "pipettes", 8, "01/11/2026");

    add("[OISEAU] Mélange Graines Canaris", "Oiseaux", "BIRD-F-01", 2, "kg", 5, "10/11/2026");
    add("[OISEAU] Spray Anti-parasites Plumes", "Oiseaux", "BIRD-S-02", 7, "sprays", 3, "25/09/2028");
    add("[OISEAU] Complément Vitamines (Dwa)", "Oiseaux", "BIRD-M-03", 1, "flacon", 3, "20/10/2026");

    add("[POISSON] Flocons Alimentaires TetraMin", "Poissons", "FISH-F-01", 20, "boîtes", 10, "01/01/2029");
    add("[POISSON] Traitement Eau Anti-chlore", "Poissons", "FISH-M-02", 4, "flacons", 5, "15/07/2027");
    add("[POISSON] Gouttes Anti-fongiques (Dwa)", "Poissons", "FISH-M-03", 12, "flacons", 4, "22/03/2028");

    add("[HAMSTER] Mélange complet Rongeurs", "Rongeurs", "HAM-F-01", 10, "sacs", 5, "18/06/2027");
    add("[HAMSTER] Shampooing poudre", "Rongeurs", "HAM-S-02", 6, "boîtes", 3, "11/04/2028");
    add("[HAMSTER] Vitamines en gouttes (Dwa)", "Rongeurs", "HAM-M-03", 15, "flacons", 5, "09/09/2027");

    add("[MATÉRIEL] Compresses stériles", "Matériel Clinique", "CP-2606", 30, "sachets", 20, "31/10/2026");
    add("[MATÉRIEL] Seringues 5ml", "Matériel Clinique", "SER-05", 200, "unités", 50, "31/12/2029");
}

// === MODULE STOCK : INTERFACE ET SIGNAUX / SLOTS ===
void StockWidget::setupUi() {
    Ui::StockPage ui;ui.setupUi(this);contentWidget=this;
    alertsNavButton=ui.Stock_alertsNavButton;
    categoryFilter=ui.Stock_categoryFilter;
    localFilter=ui.Stock_localFilter;
    localFilter->setObjectName("stockLocalFilter");
    searchLineEdit=ui.Stock_searchLineEdit;
    searchLineEdit->setPlaceholderText("Rechercher référence, nom, lot, local ou service…");
    footerLabel=ui.Stock_footerLabel;
    sortFilter=ui.Stock_sortFilter;
    stateFilter=ui.Stock_stateFilter;
    stockTable=ui.Stock_stockTable;
    for(int i=0;i<sortFilter->count();++i)sortFilter->setItemData(i,i);
    // Memes colonnes avec ou sans Oracle.
    tableModel->setHorizontalHeaderLabels(
       QStringList{"ARTICLE","LOT","DISPONIBLE","SEUIL","ÉCHÉANCE","ÉTAT","LOCAL / SERVICE"});
    stockTable->setModel(tableModel);
    stockTable->setAlternatingRowColors(true);
    stockTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    stockTable->setSelectionMode(QAbstractItemView::SingleSelection);
    stockTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    stockTable->setShowGrid(true);
    stockTable->verticalHeader()->setVisible(false);
    stockTable->verticalHeader()->setDefaultSectionSize(38);
    stockTable->horizontalHeader()->setVisible(true);
    stockTable->horizontalHeader()->setMinimumHeight(39);
    stockTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    stockTable->horizontalHeader()->setStretchLastSection(true);
    // Largeurs proportionnelles : les colonnes se partagent toute la largeur du tableau.
    auto *header=stockTable->horizontalHeader();
    connect(header,&QHeaderView::geometriesChanged,this,[this,header,previous=0]() mutable {
        const int available=header->viewport()->width();
        if(available==previous) return;   // conserve un reglage fait a la souris
        previous=available;
        const QList<int> widths={300,110,130,80,120,130,190};
        const int total=std::accumulate(widths.cbegin(),widths.cend(),0);
        const double scale=qMax(1.0,double(available)/total);
        for(int column=0;column<widths.size()-1;++column)stockTable->setColumnWidth(column,int(widths[column]*scale));
    });
    stockTable->setMinimumHeight(150);

    connect(ui.stockMovementButton,&QPushButton::clicked,this,&StockWidget::openMovementDialog);
    auto *newArticleButton=new QPushButton("Nouvel article",this);
    newArticleButton->setObjectName("stockNewArticleButton");
    newArticleButton->setCursor(Qt::PointingHandCursor);
    ui.Stock_control_2->insertWidget(ui.Stock_control_2->indexOf(ui.stockMovementButton)+1,newArticleButton);
    connect(newArticleButton,&QPushButton::clicked,this,[this](){addWeighedArticle(0);});
    auto *historyButton=new QPushButton("Historique",this);
    historyButton->setObjectName("stockMovementHistoryButton");
    historyButton->setCursor(Qt::PointingHandCursor);
    historyButton->setStyleSheet(QStringLiteral("QPushButton{background:#FFFFFF;color:%1;border:1px solid #BDD9DE;border-radius:6px;padding:8px 12px;font-weight:600;} QPushButton:hover{background:#F0F7F8;}").arg(kPrimaryDark));
    ui.Stock_control_4->insertWidget(ui.Stock_control_4->indexOf(ui.stockEditButton)+1,historyButton);
    connect(historyButton,&QPushButton::clicked,this,&StockWidget::showMovementHistory);
    connect(ui.stockExportButton,&QPushButton::clicked,this,&StockWidget::exportInventory);
    connect(ui.stockStatisticsButton,&QPushButton::clicked,this,&StockWidget::showStatistics);
    connect(ui.stockEditButton,&QPushButton::clicked,this,&StockWidget::editSelectedItem);
    connect(ui.stockDeleteButton,&QPushButton::clicked,this,&StockWidget::deleteSelectedItem);
    connect(ui.stockPurchasesButton,&QPushButton::clicked,this,&StockWidget::openPurchasesModule);
    connect(alertsNavButton,&QPushButton::clicked,this,&StockWidget::openAlertsModule);
    connect(ui.stockReplenishmentButton,&QPushButton::clicked,this,&StockWidget::openReplenishmentModule);
    connect(searchLineEdit,&QLineEdit::textChanged,this,&StockWidget::refreshTable);
    for(auto *combo:{categoryFilter,localFilter,sortFilter,stateFilter})connect(combo,&QComboBox::currentIndexChanged,this,&StockWidget::refreshTable);
}

void StockWidget::openPurchasesModule() {
    if (OracleConnection::isOracle() && !loadOracle()) return;
    if (InventoryFeatures::showPurchases(this, items, locations)) {
        refresh();
        refreshTable();
    }
}

void StockWidget::openAlertsModule() {
    {
        const QSignalBlocker groupRefreshNotifications(this);
        if (OracleConnection::isOracle() && !loadOracle()) return;
        refreshTable();
    }
    InventoryFeatures::showAlerts(this, items, [this](const QString &message) {
        emit systemAlertRequested(message);
    });
    refresh();
}

void StockWidget::openReplenishmentModule() {
    InventoryFeatures::showSmartReplenishment(this, items);
}


QString StockWidget::statusFor(const StockRecord &item) const {
    const QDate today = QDate::currentDate();
    if (item.expiry.isValid() && item.expiry < today) {
        return "Périmé";
    }
    if (item.expiry.isValid() && item.expiry <= today.addDays(30)) {
        return "Échéance proche";
    }
    if (item.quantity <= item.threshold) {
        return "Sous le seuil";
    }
    return "Disponible";
}

void StockWidget::refreshTable() {
    if (!stockTable || !categoryFilter || !searchLineEdit || !sortFilter || !stateFilter) return;

    QVector<int> visible;
    const QString query = searchLineEdit->text().trimmed();
    const QString category = categoryFilter->currentText();
    const QString state = stateFilter->currentText();

    for (int i = 0; i < items.size(); ++i) {
        const StockRecord &item = items.at(i);
        if (localFilter->currentData().toInt() > 0 && item.localId != localFilter->currentData().toInt()) continue;
        const QString itemState = statusFor(item);
        if (category != "Toutes les catégories" && item.category != category) continue;
        if (state != "Tous les états" && itemState != state) continue;
        const QString haystack = item.article + " " + item.nomArticle + " " + item.lot + " " + item.locationLabel() + " " + itemState + " " + item.expiry.toString("dd/MM/yyyy");
        if (!query.isEmpty() && !searchable(haystack).contains(searchable(query))) continue;
        visible.append(i);
    }

    const int sortMode = sortFilter->currentData().toInt();
    std::stable_sort(visible.begin(), visible.end(), [this, sortMode](int left, int right) {
        const StockRecord &a = items.at(left);
        const StockRecord &b = items.at(right);
        switch (sortMode) {
        case 1: return a.quantity < b.quantity;
        case 2: return a.quantity > b.quantity;
        case 3: return a.expiry < b.expiry;
        case 4: return a.expiry > b.expiry;
        default: return left < right;
        }
    });

    tableModel->removeRows(0, tableModel->rowCount());
    for (const int sourceRow : visible) {
        const StockRecord &record = items.at(sourceRow);
        const QString stateText = statusFor(record);
        QList<QStandardItem *> row;
        const QStringList values = {
            record.nomArticle.isEmpty() ? record.article : record.nomArticle, record.lot,
            QString::number(record.quantity) + " " + record.unit, QString::number(record.threshold),
            record.expiry.toString("dd/MM/yyyy"), stateText, record.locationLabel()};
        for (int column = 0; column < values.size(); ++column) {
            QStandardItem *cell = new QStandardItem(values.at(column));
            cell->setEditable(false); cell->setToolTip(values.at(column));
            if (column == 0) {
                cell->setData(sourceRow, Qt::UserRole);
                cell->setToolTip("Référence : " + record.article);
            }
            if (column == 5) {
                if (stateText == "Périmé") cell->setForeground(QColor("#B94A48"));
                else if (stateText == "Sous le seuil") cell->setForeground(QColor("#D47B25"));
                else if (stateText == "Échéance proche") cell->setForeground(QColor("#C87920"));
                else cell->setForeground(QColor(kPrimary));
            } else {
                cell->setForeground(QColor(kInk));
            }
            row.append(cell);
        }
        tableModel->appendRow(row);
    }
    updateFooter();
    updateAlertNavigation();
}

void StockWidget::updateFooter() {
    if (!footerLabel || !tableModel) return;
    footerLabel->setText(QString("%1 / %2 articles · %3 locaux connectés").arg(tableModel->rowCount()).arg(items.size()).arg(locations.size()));
}

QVector<int> StockWidget::selectedSourceRows() const {
    QVector<int> result;
    if (!stockTable || !stockTable->selectionModel()) return result;
    const QModelIndexList selected = stockTable->selectionModel()->selectedRows();
    for (const QModelIndex &index : selected) {
        const QStandardItem *item = tableModel->item(index.row(), 0);
        if (item) result.append(item->data(Qt::UserRole).toInt());
    }
    return result;
}

void StockWidget::openMovementDialog() {
    if(items.isEmpty()) { QMessageBox::information(this,"Mouvement de stock","Aucun article n’est disponible."); return; }
    QDialog dialog(this); dialog.setWindowTitle("Enregistrer un mouvement de stock"); dialog.setMinimumWidth(500);
    auto *layout=new QVBoxLayout(&dialog); auto *form=new QFormLayout;
    auto *articleBox=new QComboBox;
    for(const auto &item:items) articleBox->addItem(item.movementLabel(),item.idArticle>0?QVariant(item.idArticle):QVariant(item.article));
    auto *typeBox=new QComboBox; typeBox->addItem("Entrée — ajout au stock","ENTREE"); typeBox->addItem("Sortie — retrait du stock","SORTIE");
    auto *quantity=new QDoubleSpinBox; quantity->setRange(0.01,999999); quantity->setDecimals(2); quantity->setValue(1);
    auto *unitLabel=new QLabel;
    auto updateUnit=[&](int index){unitLabel->setText(index>=0&&index<items.size()?items.at(index).unit:QString());};
    connect(articleBox,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,updateUnit); updateUnit(0);
    form->addRow("Article / lot",articleBox); form->addRow("Type",typeBox); form->addRow("Quantité",quantity); form->addRow("Unité",unitLabel); layout->addLayout(form);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel); buttons->button(QDialogButtonBox::Save)->setText("Enregistrer"); buttons->button(QDialogButtonBox::Cancel)->setText("Annuler"); layout->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,&dialog,[&](){
        const int index=articleBox->currentIndex(); if(index<0||index>=items.size()) return;
        const StockRecord item=items.at(index); const double amount=quantity->value();
        const bool isOut=typeBox->currentData().toString()=="SORTIE";
        if(isOut && amount>item.quantity) { QMessageBox::warning(&dialog,"Stock insuffisant",QString("Disponible : %1 %2.").arg(item.quantity).arg(item.unit)); return; }
        if(amount!=std::floor(amount)) { QMessageBox::warning(&dialog,"Quantité invalide","Le stock de cet article est géré en nombres entiers. Saisissez une quantité entière."); return; }
        items[index].quantity=static_cast<int>(isOut?item.quantity-amount:item.quantity+amount);
        if(!persistStock()) return;
        QString error;
        if(!StockJournal::mouvement(item.idArticle,typeBox->currentData().toString(),amount,QStringLiteral("Mouvement manuel"),&error,item.article,item.unit))
            QMessageBox::warning(&dialog,"Journal de stock",error);
        refreshTable(); dialog.accept();
    });
    dialog.exec();
}

void StockWidget::showMovementHistory() {
    QString error; const auto movements=StockJournal::mouvements(&error);
    if(!error.isEmpty()) { QMessageBox::warning(this,"Historique des mouvements",error); return; }
    QDialog dialog(this); dialog.setWindowTitle("Historique des mouvements de stock"); dialog.resize(900,560);
    auto *layout=new QVBoxLayout(&dialog); auto *title=new QLabel("Entrées et sorties par article, lot et unité");
    title->setStyleSheet(QStringLiteral("font-size:18px;font-weight:700;color:%1").arg(kPrimaryDark)); layout->addWidget(title);
    auto *table=new QTableWidget(movements.size(),5); table->setHorizontalHeaderLabels({"Date / heure","Mouvement","Article / lot","Quantité","Référence"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); table->verticalHeader()->hide(); table->setEditTriggers(QAbstractItemView::NoEditTriggers); table->setAlternatingRowColors(true);
    for(int row=0;row<movements.size();++row) {
        const auto &movement=movements.at(row); const auto found=std::find_if(items.cbegin(),items.cend(),[&](const StockRecord &item){return movement.articleId>0?item.idArticle==movement.articleId:item.article==movement.article;});
        const QString product=found!=items.cend()?found->movementLabel():movement.article;
        const QString unit=movement.unit.isEmpty()&&found!=items.cend()?found->unit:movement.unit;
        const QString type=movement.type=="SORTIE"?"Sortie":"Entrée";
        const QString amount=QString("%1 %2").arg(QLocale().toString(movement.quantity,'f',movement.quantity==std::floor(movement.quantity)?0:2),unit);
        const QStringList values{movement.dateTime.toLocalTime().toString("dd/MM/yyyy HH:mm"),type,product,amount,movement.reference};
        for(int col=0;col<values.size();++col) table->setItem(row,col,new QTableWidgetItem(values.at(col)));
        table->item(row,1)->setForeground(movement.type=="SORTIE"?QColor("#B94A48"):QColor("#26845C"));
    }
    layout->addWidget(table,1); auto *close=new QPushButton("Fermer"); connect(close,&QPushButton::clicked,&dialog,&QDialog::accept); layout->addWidget(close,0,Qt::AlignRight); dialog.exec();
}

void StockWidget::addWeighedArticle(double kg, bool existing) {
    if (existing) {
        QStringList labels;
        for (const auto &item : items)
            labels << QString("%1 · %2").arg(labels.size() + 1).arg(item.movementLabel());
        if (labels.isEmpty()) {
            QMessageBox::information(this, tr("Poids du lot"), tr("Aucun article disponible."));
            return;
        }
        bool ok = false;
        const QString choice = QInputDialog::getItem(this, tr("Poids du lot"), tr("Article / lot"), labels, 0, false, &ok);
        const int index = labels.indexOf(choice);
        if (ok && index >= 0) editArticle(index, kg);
        return;
    }
    if (OracleConnection::isOracle() && locations.isEmpty()) {
        QMessageBox::information(this, "Local requis", "Créez d’abord un local dans la gestion des locaux.");
        return;
    }
    StockRecord emptyRecord;
    emptyRecord.lotWeightKg = kg;
    emptyRecord.localId = localFilter->currentData().toInt();
    if (emptyRecord.localId <= 0 && !locations.isEmpty()) emptyRecord.localId = locations.first().id;
    if (OracleConnection::isOracle()) emptyRecord.article = Stock::nextReference(items);
    emptyRecord.category = "Matériel Clinique";
    emptyRecord.quantity = 0;
    emptyRecord.unit = "unités";
    emptyRecord.threshold = 1;
    emptyRecord.expiry = QDate::currentDate().addYears(1);
    ProductEditDialog addDialog(emptyRecord, "Ajouter un nouvel article", items, locations, -1, this);
    if (addDialog.exec() != QDialog::Accepted) return;

    items.append(addDialog.result());
    if (persistStock()) refreshTable();
}

void StockWidget::editSelectedItem() {
    const QVector<int> selected = selectedSourceRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "Modifier un article", "Sélectionnez d'abord une ligne du tableau.");
        return;
    }
    if (selected.size() != 1) {
        QMessageBox::information(this, "Modifier un article", "Sélectionnez un seul article à modifier.");
        return;
    }
    editArticle(selected.first());
}

void StockWidget::editArticle(int index, double kg) {
    if (index < 0 || index >= items.size()) return;
    StockRecord candidate = items.at(index);
    const StockRecord before = candidate;
    if (kg > 0) candidate.lotWeightKg = kg;
    ProductEditDialog dialog(candidate, "Modifier un article", items, locations, index, this);
    if (dialog.exec() == QDialog::Accepted) {
        const StockRecord after=dialog.result();
        items[index] = after;
        if(!persistStock()) return;
        const int delta=after.quantity-before.quantity;
        if(delta!=0) {
            QString error;
            const QString type=delta>0?QStringLiteral("ENTREE"):QStringLiteral("SORTIE");
            if(!StockJournal::mouvement(after.idArticle,type,std::abs(delta),QStringLiteral("Modification de la quantité"),&error,after.article,after.unit))
                QMessageBox::warning(this,"Journal de stock",error);
        }
        refreshTable();
    }
}

void StockWidget::deleteSelectedItem() {
    QVector<int> selected = selectedSourceRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "Supprimer un article", "Sélectionnez d'abord une ligne du tableau.");
        return;
    }
    const auto answer = QMessageBox::question(this, "Confirmer la suppression",
                                               selected.size() == 1 ? "Supprimer cet article du stock ?" : "Supprimer les articles sélectionnés ?",
                                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return;
    QVector<StockRecord> removed;
    for(const int index:selected) if(index>=0&&index<items.size()) removed.append(items.at(index));
    std::sort(selected.begin(), selected.end(), std::greater<int>());
    for (const int index : selected) {
        if (index >= 0 && index < items.size()) items.removeAt(index);
    }
    if(!persistStock()) return;
    QString journalError;
    for(const auto &item:removed) if(item.quantity>0)
        if(!StockJournal::mouvement(item.idArticle,"SORTIE",item.quantity,"Article supprimé",&journalError,item.article,item.unit)) break;
    if(!journalError.isEmpty()) QMessageBox::warning(this,"Journal de stock",journalError);
    refreshTable();
}

void StockWidget::showStatistics() {
    if (OracleConnection::isOracle() && !loadOracle()) return;
    QDialog dialog(this);
    dialog.setWindowTitle("Statistiques du stock");
    dialog.setObjectName("stockStatisticsDialog");
    dialog.resize(940, 680);
    dialog.setStyleSheet(QStringLiteral(
        "QDialog#stockStatisticsDialog{background:#EAF4F6;color:#263B42;font-family:'Segoe UI';}"
        "QDialog#stockStatisticsDialog QLabel{color:#263B42;background:transparent;}"
        "QDialog#stockStatisticsDialog QComboBox{background:#FFFFFF;color:#263B42;border:1px solid #BDD9DE;border-radius:6px;padding:6px;min-height:22px;}"
        "QDialog#stockStatisticsDialog QTabWidget::pane{background:#F7FBFC;border:1px solid #D8E9EC;border-radius:8px;padding:6px;}"
        "QDialog#stockStatisticsDialog QTabBar::tab{background:#E4EFF1;color:#225A64;border:1px solid #D8E9EC;padding:8px 12px;border-top-left-radius:5px;border-top-right-radius:5px;}"
        "QDialog#stockStatisticsDialog QTabBar::tab:selected{background:#397F8D;color:#FFFFFF;}"
        "QDialog#stockStatisticsDialog QTableWidget{background:#FFFFFF;alternate-background-color:#F3F8F9;color:#263B42;gridline-color:#E2EEF0;border:1px solid #D8E9EC;selection-background-color:#D6ECEF;selection-color:#263B42;}"
        "QDialog#stockStatisticsDialog QHeaderView::section{background:#397F8D;color:#FFFFFF;font-weight:700;padding:8px;border:none;border-right:1px solid #2E7280;}"
        "QDialog#stockStatisticsDialog QPushButton{background:#397F8D;color:#FFFFFF;border:none;border-radius:6px;padding:8px 14px;font-weight:600;}"
        "QDialog#stockStatisticsDialog QPushButton:hover{background:#225A64;}"));
    auto *root = new QVBoxLayout(&dialog);
    auto *title = new QLabel("Statistiques du stock");
    title->setStyleSheet(QString("font-size:22px; font-weight:800; color:%1").arg(kPrimaryDark));
    root->addWidget(title);

    auto *filters = new QHBoxLayout;
    auto *room = new QComboBox;
    room->addItem("Tous les locaux");
    for (const auto &location : locations) room->addItem(location.label(), location.id);
    auto *period = new QComboBox;
    for (int days : {30, 90, 180}) period->addItem(QString("%1 jours").arg(days), days);
    filters->addWidget(new QLabel("Local"));
    filters->addWidget(room, 1);

    root->addLayout(filters);

    auto *tabs = new QTabWidget;
    auto *levels = new QWidget;
    auto *levelLayout = new QVBoxLayout(levels);
    auto *unitBar = new QHBoxLayout;
    auto *unitFilter = new QComboBox;
    unitFilter->setObjectName("stockCurveUnit");
    unitBar->addWidget(new QLabel("Unité de stock"));
    unitBar->addWidget(unitFilter);
    unitBar->addStretch();
    unitBar->addWidget(new QLabel("<font color='#1E5A68'>●</font> Disponible &nbsp;&nbsp; "
                                  "<font color='#D46A45'>●</font> Seuil minimum"));
    levelLayout->addLayout(unitBar);
    auto *levelCurve = new StockStatsCurve;
    levelCurve->setObjectName("stockQuantityCurve");
    levelLayout->addWidget(levelCurve, 1);
    tabs->addTab(levels, "Quantités par lot");

    auto *expiry = new QWidget;
    auto *expiryLayout = new QVBoxLayout(expiry);
    auto *heading = new QLabel("Échéances des lots en stock");
    heading->setStyleSheet("font-size:16px; font-weight:700");
    auto *horizon = new QHBoxLayout;
    horizon->addWidget(heading, 1);
    horizon->addWidget(new QLabel("Horizon"));
    horizon->addWidget(period);
    expiryLayout->addLayout(horizon);
    expiryLayout->addWidget(new QLabel("Projection à quantité constante, selon la date de péremption de chaque lot."));
    const QStringList seriesNames{"Lots périmés", "Échéance dans les 30 jours"};
    auto *legend = new QLabel("<font color='#7963BA'>●</font> Lots périmés &nbsp;&nbsp; "
                              "<font color='#D48C23'>●</font> Échéance dans les 30 jours");
    expiryLayout->addWidget(legend);
    auto *curve = new ServiceCurve;
    curve->setObjectName("stockExpiryCurve");
    curve->setAccessibleName("Projection des lots périmés et des lots proches de leur échéance");
    curve->setSeriesNames(seriesNames);
    expiryLayout->addWidget(curve, 1);
    tabs->addTab(expiry, "Péremption");
    root->addWidget(tabs, 3);

    auto *priorities = new QLabel("Lots à traiter aujourd’hui");
    priorities->setStyleSheet("font-size:16px; font-weight:700");
    root->addWidget(priorities);
    auto *table = new QTableWidget;
    table->setObjectName("stockPriorityLots");
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Article / lot", "Local", "Disponible", "Seuil minimum", "Échéance", "Alerte"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->hide();
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    root->addWidget(table, 2);

    const auto redraw = [&] {
        const QDate today = QDate::currentDate();
        QVector<StockRecord> selected;
        for (const auto &item : items)
            if (!room->currentData().isValid() || item.localId == room->currentData().toInt())
                selected.append(item);

        QStringList lotLabels;
        QVector<int> quantities, thresholds;
        for (const auto &item : selected) {
            const QString unit = item.unit.isEmpty() ? QStringLiteral("unité") : item.unit;
            if (unit != unitFilter->currentText()) continue;
            lotLabels.append(item.lot.isEmpty() ? item.article : item.article + " / " + item.lot);
            quantities.append(item.quantity);
            thresholds.append(item.threshold);
        }
        levelCurve->setSeriesData(lotLabels, {"Disponible", "Seuil minimum"}, {quantities, thresholds},
                                  "Quantité et seuil par lot · " + unitFilter->currentText());
        QVector<QDate> dates;
        QVector<QVector<double>> series(2);
        const bool hasDatedStock = std::any_of(selected.cbegin(), selected.cend(), [](const StockRecord &item) {
            return item.quantity > 0 && item.expiry.isValid();
        });
        if (hasDatedStock) {
            for (int day = 0; day <= period->currentData().toInt(); ++day) {
                const auto date = today.addDays(day);
                dates.append(date);
                int expired = 0, approaching = 0;
                for (const auto &item : selected) {
                    if (item.quantity <= 0 || !item.expiry.isValid()) continue;
                    const auto remaining = date.daysTo(item.expiry);
                    if (remaining < 0) ++expired;
                    else if (remaining <= 30) ++approaching;
                }
                series[0].append(expired);
                series[1].append(approaching);
            }
        }
        curve->setSeries(dates, series, "lots");
        const auto alerts = InventoryFeatures::activeAlerts(selected);
        table->setRowCount(alerts.size());
        for (int row = 0; row < alerts.size(); ++row) {
            const auto &alert = alerts[row];
            const auto &item = alert.item;
            const QStringList cells{item.article + " / " + item.lot, item.locationLabel(),
                QString::number(item.quantity) + " " + item.unit, QString::number(item.threshold),
                item.expiry.isValid() ? item.expiry.toString("dd/MM/yyyy") : QStringLiteral("—"), alert.kind};
            for (int col = 0; col < cells.size(); ++col) {
                auto *cell = new QTableWidgetItem(cells[col]);
                cell->setToolTip(cells[col]);
                table->setItem(row, col, cell);
            }
        }
        priorities->setText(alerts.isEmpty() ? "Aucune alerte de stock aujourd’hui" : "Lots à traiter aujourd’hui");
    };
    const auto changeRoom = [&] {
        const auto previous = unitFilter->currentText();
        const QSignalBlocker blocker(unitFilter);
        unitFilter->clear();
        for (const auto &item : items) {
            if (room->currentData().isValid() && item.localId != room->currentData().toInt()) continue;
            const auto unit = item.unit.isEmpty() ? QStringLiteral("unité") : item.unit;
            if (unitFilter->findText(unit) < 0) unitFilter->addItem(unit);
        }
        unitFilter->setCurrentText(previous);
        redraw();
    };
    connect(unitFilter, &QComboBox::currentIndexChanged, &dialog, redraw);
    connect(room, &QComboBox::currentIndexChanged, &dialog, changeRoom);
    connect(period, &QComboBox::currentIndexChanged, &dialog, redraw);
    changeRoom();
    QDialogButtonBox *buttons = actionBox(QDialogButtonBox::Close);
    buttons->button(QDialogButtonBox::Close)->setText("Fermer");
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    dialog.exec();
}

void StockWidget::setLocations(const QVector<StockLocation> &rooms) {
    locations = rooms;
    const int selected = localFilter->currentData().toInt();
    const QSignalBlocker guard(localFilter);
    localFilter->clear();
    localFilter->addItem("Tous les locaux", 0);
    QHash<int, StockLocation> byId;
    for (const auto &room : locations) {
        localFilter->addItem(room.label(), room.id);
        byId.insert(room.id, room);
    }
    localFilter->setCurrentIndex(qMax(0, localFilter->findData(selected)));
    for (auto &item : items) {
        item.location = byId.value(item.localId);
        if (!item.category.isEmpty() && categoryFilter->findText(item.category) < 0)
            categoryFilter->addItem(item.category);
    }
    refreshTable();
}

void StockWidget::refresh() { if(OracleConnection::isOracle()) loadOracle(); refreshTable(); }
void StockWidget::focusSearch() { searchLineEdit->setFocus(); searchLineEdit->selectAll(); }
void StockWidget::paintEvent(QPaintEvent *) { QPainter p(this); Design::paintWorkspace(p,rect()); }
bool StockWidget::exportInventoryPdf(const QString &path, QString *error) const {
    QString html="<html><body style='font-family:Segoe UI; color:#34545e; font-size:9pt;'><h1 style='color:#225b66;'>ANIWORLD - Inventaire du stock</h1>";
    html+="<p>"+QString(OracleConnection::isOracle()?"Inventaire enregistré dans Oracle":"DÉMONSTRATION - DONNÉES FICTIVES")+"<br/>Édité le "+QDate::currentDate().toString("dd/MM/yyyy")+"<br/>"+Invoice::escape(categoryFilter->currentText())+" · Recherche : "+Invoice::escape(searchLineEdit->text())+"</p>";
    html+="<table width='100%' cellspacing='0' cellpadding='7'><thead><tr bgcolor='#367e8b'>";
    for(int col=0;col<tableModel->columnCount();++col) html+="<th style='color:white;'>"+Invoice::escape(tableModel->headerData(col,Qt::Horizontal).toString())+"</th>";
    html+="</tr></thead>";
    for(int row=0;row<tableModel->rowCount();++row) {
        html+=row%2?"<tr bgcolor='#edf5f6'>":"<tr>";
        for(int col=0;col<tableModel->columnCount();++col) html+="<td>"+Invoice::escape(tableModel->index(row,col).data().toString())+"</td>";
        html+="</tr>";
    }
    html+="</table><p>"+QString::number(tableModel->rowCount())+" article(s) affiché(s).</p></body></html>";
    return Invoice::writeDocument(path,html,"Inventaire du stock",error);
}
void StockWidget::exportInventory() {
    QString path=QFileDialog::getSaveFileName(this,"Exporter les articles affichés", "ANIWORLD-stock.pdf","Document PDF (*.pdf)");
    if(path.isEmpty()) return;
    if(!path.endsWith(".pdf",Qt::CaseInsensitive)) path+=".pdf";
    QString error;
    if(!exportInventoryPdf(path,&error)) { QMessageBox::warning(this,"Export impossible",error); return; }
    footerLabel->setText("Inventaire affiché exporté en PDF");
}

void StockWidget::setAlertNotificationsEnabled(bool enabled) {
    if (enabled == alertTimer->isActive()) return;
    if (enabled) {
        alertTimer->start();
        QTimer::singleShot(0, this, &StockWidget::updateAlertNavigation);
    } else {
        alertTimer->stop();
        notifiedAlerts.clear();
        lastDesktopMessage.clear();
        if (trayIcon) trayIcon->hide();
    }
}

void StockWidget::updateAlertNavigation() {
    if (!alertsNavButton) return;
    const auto alerts = InventoryFeatures::activeAlerts(items);
    const int activeAlertCount = alerts.size();
    if (alertTimer && alertTimer->isActive() && m_storageReady) {
        QSet<QStringList> active;
        QString first;
        int fresh = 0;
        for (const auto &alert : alerts) {
            const auto &item = alert.item;
            const QStringList key{item.article, item.lot, alert.kind};
            active.insert(key);
            if (notifiedAlerts.contains(key)) continue;
            if (++fresh == 1) {
                first = QString("%1 — %2\nLot %3 · %4\n%5")
                    .arg(alert.kind, item.nomArticle.isEmpty() ? item.article : item.nomArticle,
                         item.lot.isEmpty() ? QStringLiteral("sans référence") : item.lot,
                         item.locationLabel(), alert.details);
            }
        }
        notifiedAlerts = active;
        if (fresh > 1) first += QString("\nAutres alertes nouvelles : %1").arg(fresh - 1);
        if (fresh) emit systemAlertRequested(first);
    }
    alertsNavButton->setText(QString("⚠   Alertes de stock (%1)").arg(activeAlertCount));
    alertsNavButton->setStyleSheet(QString(
        "QPushButton { text-align:left; background:%1; color:%2; border:1px solid %3; border-radius:7px; padding:10px 14px; font-weight:%4; } "
        "QPushButton:hover { background:%5; }")
        .arg(activeAlertCount > 0 ? QString("#FBEAEA") : QString("#F8FCFC"),
             activeAlertCount > 0 ? QString("#B94A48") : QString("#225A64"),
             activeAlertCount > 0 ? QString("#F0CCCA") : QString("#D8E9EC"),
             activeAlertCount > 0 ? QString("700") : QString("600"),
             activeAlertCount > 0 ? QString("#F9DEDC") : QString("#EAF5F6")));
}

