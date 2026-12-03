#include "coldchaindialog.h"
#include "coldchain.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QLocale>
#include <QMessageBox>

ColdChainDialog::ColdChainDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Chaîne du froid des vaccins");
    resize(900, 680);
    ColdChain *cc = ColdChain::instance();
    cc->verifierOracle();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(12);

    auto *title = new QLabel(QString::fromUtf8("🧊  Chaîne du froid des vaccins"));
    title->setObjectName("statisticsTitle");
    root->addWidget(title);
    auto *sub = new QLabel(QString::fromUtf8("Les vaccins doivent rester entre %1 et %2 °C. Un capteur Arduino mesure la température du frigo ; "
                                             "l'application décide (Normal / Danger) et commande la LED, le buzzer et l'écran. "
                                             "Aide à la décision : le vétérinaire vérifie les vaccins selon les consignes du fabricant.")
                               .arg(int(ColdChain::kMin)).arg(int(ColdChain::kMax)));
    sub->setObjectName("statisticsSubtitle");
    sub->setWordWrap(true);
    root->addWidget(sub);

    m_temp = new QLabel("—");
    QFont f = m_temp->font();
    f.setPointSize(40);
    f.setBold(true);
    m_temp->setFont(f);
    m_temp->setAlignment(Qt::AlignCenter);
    root->addWidget(m_temp);

    m_etat = new QLabel;
    m_etat->setAlignment(Qt::AlignCenter);
    QFont f2 = m_etat->font();
    f2.setPointSize(14);
    f2.setBold(true);
    m_etat->setFont(f2);
    root->addWidget(m_etat);

    m_infos = new QLabel;
    m_infos->setObjectName("statisticsSubtitle");
    m_infos->setAlignment(Qt::AlignCenter);
    root->addWidget(m_infos);

    m_message = new QLabel;
    m_message->setWordWrap(true);
    m_message->setAlignment(Qt::AlignCenter);
    root->addWidget(m_message);

    // --- Branchement de l'Arduino
    auto *rowPort = new QHBoxLayout;
    rowPort->addWidget(new QLabel("Port capteur (INPUT) :"));
    m_portIn = new QComboBox;
    rowPort->addWidget(m_portIn);
    rowPort->addWidget(new QLabel("Port alarme (OUTPUT) :"));
    m_portOut = new QComboBox;
    rowPort->addWidget(m_portOut);
    auto *btnPorts = new QPushButton("Actualiser");
    btnPorts->setObjectName("outlineButton");
    rowPort->addWidget(btnPorts);
    m_btnConnecter = new QPushButton("Connecter");
    m_btnConnecter->setObjectName("primaryButton");
    rowPort->addWidget(m_btnConnecter);
    root->addLayout(rowPort);

    // --- Simulation (sans matériel)
    auto *rowSim = new QHBoxLayout;
    rowSim->addWidget(new QLabel("Simulation (sans Arduino) :"));
    m_spinSim = new QDoubleSpinBox;
    m_spinSim->setRange(-20, 40);
    m_spinSim->setDecimals(1);
    m_spinSim->setSingleStep(0.5);
    m_spinSim->setValue(5.0);
    m_spinSim->setSuffix(" °C");
    rowSim->addWidget(m_spinSim);
    auto *btnSim = new QPushButton("Envoyer cette température");
    btnSim->setObjectName("simulateFridgeReading");
    rowSim->addWidget(btnSim);
    rowSim->addStretch();
    m_btnSilence = new QPushButton(QString::fromUtf8("🔕  Silence"));
    m_btnSilence->setObjectName("outlineButton");
    rowSim->addWidget(m_btnSilence);
    root->addLayout(rowSim);

    m_table = new QTableWidget(0, 5);
    m_table->setObjectName("statisticsTable");
    m_table->setHorizontalHeaderLabels({ "Date et heure", "Température", "État", "Porte", "Source" });
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    root->addWidget(m_table, 1);

    m_oracle = new QLabel;
    m_oracle->setObjectName("statisticsSubtitle");
    m_oracle->setWordWrap(true);
    root->addWidget(m_oracle);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    auto *btnClose = new QPushButton("Fermer");
    btnClose->setObjectName("outlineButton");
    buttons->addWidget(btnClose);
    root->addLayout(buttons);

    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);
    connect(btnPorts, &QPushButton::clicked, this, &ColdChainDialog::onActualiserPorts);
    connect(m_btnConnecter, &QPushButton::clicked, this, &ColdChainDialog::onConnecter);
    connect(btnSim, &QPushButton::clicked, this, &ColdChainDialog::onSimuler);
    connect(m_btnSilence, &QPushButton::clicked, this, []() { ColdChain::instance()->silence(); });
    connect(cc, &ColdChain::changed, this, &ColdChainDialog::rafraichir);

    onActualiserPorts();
    rafraichir();
}

void ColdChainDialog::onActualiserPorts()
{
    const QString a = m_portIn->currentText(), b = m_portOut->currentText();
    m_portIn->clear();
    m_portOut->clear();
    m_portOut->addItem("(même port)");
    for (const QString &p : ColdChain::ports()) {
        m_portIn->addItem(p);
        m_portOut->addItem(p);
    }
    if (!a.isEmpty()) m_portIn->setCurrentText(a);
    if (!b.isEmpty()) m_portOut->setCurrentText(b);
}

void ColdChainDialog::onConnecter()
{
    ColdChain *cc = ColdChain::instance();
    if (cc->connecte()) {
        cc->deconnecter();
        return;
    }
    if (m_portIn->currentText().isEmpty()) {
        QMessageBox::information(this, "Arduino",
            ColdChain::serialDisponible()
                ? "Aucun port série détecté. Branchez l'Arduino en USB puis cliquez sur « Actualiser »."
                : "Le module Qt SerialPort n'est pas installé dans ce kit Qt : utilisez la simulation, "
                  "ou installez « Qt Serial Port » (Qt Maintenance Tool) puis recompilez.");
        return;
    }
    QString err;
    const QString out = m_portOut->currentIndex() == 0 ? QString() : m_portOut->currentText();
    if (!cc->connecter(m_portIn->currentText(), out, &err))
        QMessageBox::warning(this, "Arduino", err);
}

void ColdChainDialog::onSimuler()
{
    ColdChain::instance()->simuler(m_spinSim->value());
}

void ColdChainDialog::rafraichir()
{
    ColdChain *cc = ColdChain::instance();
    const QLocale fr(QLocale::French);

    if (cc->etat() == ColdChain::Inconnu) {
        m_temp->setText("—");
        m_temp->setStyleSheet("color:#7A8B93;");
        m_etat->setText(QString::fromUtf8("En attente d'une mesure"));
        m_etat->setStyleSheet("color:#7A8B93;");
        m_message->clear();
    } else {
        m_temp->setText(fr.toString(cc->temperature(), 'f', 1) + " °C");
        const bool danger = cc->horsPlage();
        m_temp->setStyleSheet(danger ? "color:#C45458;" : "color:#2E8B57;");
        m_etat->setText(danger ? QString::fromUtf8("🔴  DANGER — hors de 2-8 °C") : QString::fromUtf8("🟢  NORMAL — dans la plage recommandée"));
        m_etat->setStyleSheet(danger ? "color:#C45458;" : "color:#2E8B57;");
        m_message->setText(danger ? cc->messageAlerte() : QString());
        m_message->setStyleSheet("color:#C45458; font-weight:700;");
    }

    QStringList infos;
    infos << "Source : " + (cc->source().isEmpty() ? QString::fromUtf8("aucune") : cc->source());
    if (cc->enSimulation())
        infos << QString::fromUtf8("SIMULATION (aucune mesure réelle)");
    if (cc->derniereLecture().isValid())
        infos << "Dernière lecture : " + fr.toString(cc->derniereLecture(), "dd/MM/yyyy HH:mm:ss");
    infos << QString::fromUtf8("Porte : ") + (cc->porteOuverte() ? QString::fromUtf8("ouverte") : QString::fromUtf8("fermée"));
    if (cc->silencieux() && cc->horsPlage())
        infos << QString::fromUtf8("buzzer coupé");
    if (!cc->erreur().isEmpty())
        infos << QString::fromUtf8("⚠ ") + cc->erreur();
    m_infos->setText(infos.join("   ·   "));

    if (auto *button = findChild<QPushButton *>("simulateFridgeReading"))
        button->setEnabled(!cc->connecte());
    m_btnConnecter->setText(cc->connecte() ? "Déconnecter" : "Connecter");

    const QList<FridgeReading> h = cc->historique();
    m_table->setRowCount(qMin(h.size(), 30));
    for (int i = 0; i < m_table->rowCount(); ++i) {
        const FridgeReading &r = h[i];
        m_table->setItem(i, 0, new QTableWidgetItem(fr.toString(r.date, "dd/MM/yyyy HH:mm:ss")));
        m_table->setItem(i, 1, new QTableWidgetItem(fr.toString(r.temperature, 'f', 1) + " °C"));
        auto *etat = new QTableWidgetItem(r.etat);
        etat->setForeground(r.etat == "Danger" ? QColor("#C45458") : QColor("#2E8B57"));
        m_table->setItem(i, 2, etat);
        m_table->setItem(i, 3, new QTableWidgetItem(r.porteOuverte ? "ouverte" : "fermée"));
        m_table->setItem(i, 4, new QTableWidgetItem(r.source));
    }

    if (cc->oracleActif())
        m_oracle->setText(QString::fromUtf8("🗄 Enregistrement Oracle actif (table FRIGO_TEMPERATURE) : %1 mesure(s) enregistrée(s) depuis l'ouverture.%2")
                              .arg(cc->nbEnregistres())
                              .arg(cc->erreurOracle().isEmpty() ? QString() : QString::fromUtf8("  ⚠ ") + cc->erreurOracle()));
    else
        m_oracle->setText(QString::fromUtf8("🗄 Enregistrement Oracle inactif : ") + cc->erreurOracle());
}
