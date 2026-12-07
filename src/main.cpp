#include <QApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPdfDocument>
#include <QPushButton>
#include <QSqlError>
#include <QVBoxLayout>
#include <cstdio>
#include "stock/stockwidget.h"
#include "database/oracleconnection.h"
#include "ui/design.h"
#include "arduino/arduinousbbadge.h"
#include "dialogs/scaleweighingdialog.h"
#include "login/loginwindow.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    const QStringList arguments=app.arguments();
    if(arguments.size()>=3 && arguments.at(1)==QStringLiteral("--extract-pdf-helper")) {
        QPdfDocument document;
        if(document.load(arguments.at(2))!=QPdfDocument::Error::None) return 2;
        QString text;
        const int pageLimit=qMin(document.pageCount(),100);
        for(int page=0;page<pageLimit;++page) text+=document.getAllText(page).text()+QLatin1Char('\n');
        QFile output;
        if(!output.open(stdout,QIODevice::WriteOnly)) return 3;
        const QByteArray utf8=text.toUtf8();
        if(output.write(utf8)!=utf8.size()) return 4;
        output.flush();
        return text.trimmed().isEmpty()?5:0;
    }
    app.setOrganizationName("ANIWORLD");
    app.setApplicationName("ANIWORLD");
    app.setApplicationDisplayName("ANIWORLD — Stock");
    QLocale::setDefault(QLocale(QLocale::French, QLocale::Tunisia));
    app.setFont(QFont("Segoe UI", 10));
    Design::applyTheme();
    app.setWindowIcon(QIcon(Design::brand("logo", QSize(128,128))));
    const bool oracle = !app.arguments().contains("--demo") &&
        (OracleConnection::configured() || app.arguments().contains("--oracle"));
    QSqlDatabase db;
    QString error;
    if (oracle) {
        if (!OracleConnection::open(db, &error)) {
            QMessageBox::critical(nullptr,"Connexion Oracle",error);
            return 1;
        }
    } else {
        db = QSqlDatabase::addDatabase("QSQLITE","aniworld-services");
        db.setDatabaseName(":memory:");
        if (!db.open() || !Accounts::initialize(db,&error)) {
            QMessageBox::critical(nullptr,"Comptes de démonstration",error.isEmpty()?db.lastError().text():error);
            return 1;
        }
    }
    LoginWindow login(!oracle);
    QWidget window;
    window.setWindowTitle("ANIWORLD — Gestion du stock");
    auto *layout = new QVBoxLayout(&window);
    auto *header = new QHBoxLayout;
    layout->addLayout(header);
    header->addWidget(new QLabel(oracle?"Oracle · connecté":"Démonstration · inventaire non enregistré"));
    header->addStretch();
    auto *usb = new ArduinoUsbBadge;
    header->addWidget(usb);
    auto *logout = new QPushButton("Se déconnecter");
    header->addWidget(logout);
    StockWidget *stock = nullptr;
    auto weigh = [&] {
        if (!window.isVisible() || !stock || usb->detectedPort().isEmpty() || QApplication::activeModalWidget()) return;
        ScaleWeighingDialog dialog(&window,false,true,usb->detectedPort());
        if (dialog.exec()==QDialog::Accepted && dialog.confirmedKg()>0)
            stock->addWeighedArticle(dialog.confirmedKg(),dialog.forExisting());
    };
    QObject::connect(usb,&QToolButton::clicked,&window,weigh);
    QObject::connect(usb,&ArduinoUsbBadge::boardAttached,&window,[&]{QTimer::singleShot(0,&window,weigh);});
    QObject::connect(&login,&LoginWindow::loginSucceeded,&window,[&](const QString &) {
        if (!Accounts::allows(login.authenticatedRole(),2)) {
            QMessageBox::warning(&login,"Accès au stock","Connectez-vous avec un compte Stock ou Admin.");
            login.prepareForLogin();
            return;
        }
        if (!stock) {
            stock = new StockWidget(&window);
            layout->addWidget(stock);
            if (!oracle) {
                QFile file(":/data/locaux-initial.json");
                QVector<StockLocation> rooms;
                if (file.open(QIODevice::ReadOnly))
                    for (const auto &item : QJsonDocument::fromJson(file.readAll()).array()) {
                        const auto room=item.toObject();
                        rooms.append({room["id"].toInt(),room["name"].toString(),room["type"].toString(),room["floor"].toInt(),{},{},{}});
                    }
                stock->setLocations(rooms);
            }
        } else stock->refresh();
        window.showMaximized();
        login.hide();
        stock->setAlertNotificationsEnabled(true);
    });
    QObject::connect(logout,&QPushButton::clicked,&window,[&] {
        stock->setAlertNotificationsEnabled(false);
        login.showAfterLogout();
        window.hide();
    });
    login.show();
    return app.exec();
}
