#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <QTextStream>
#include <QLocale>
#include "database/databasemanager.h"
#include "database/oracleconnection.h"
#include "ui/design.h"
#include "appcontroller.h"
#include "modules/stock/lecturepdf.h"
int main(int argc,char **argv) {
 QApplication app(argc,argv);
 // Module Stock : l'application se relance elle-meme pour lire le texte d'une facture PDF.
 if(LecturePdf::demandee(app.arguments()))return LecturePdf::executer(app.arguments());
 app.setApplicationName("ANIWORLD");app.setOrganizationName("ANIWORLD");
 app.setApplicationDisplayName("ANIWORLD");app.setFont(QFont("Segoe UI",10));
 app.setWindowIcon(QIcon(":/brand/logo.png"));
 QLocale::setDefault(QLocale(QLocale::French,QLocale::Tunisia));Design::applyTheme();
 auto &db=DatabaseManager::instance();const bool check=app.arguments().contains("--check-oracle");
 if(!db.initializeOracle()) {if(check)QTextStream(stderr)<<db.lastError();else QMessageBox::critical(nullptr,"Connexion Oracle","Connexion à Oracle impossible.\nVérifiez la source ODBC 64 bits « Source_Projet2A18 », l'utilisateur, le mot de passe et qu'Oracle est démarré.\n\n"+db.lastError());return 1;}
 if(check){QString error;auto report=OracleConnection::diagnostic(&error);QTextStream(stdout)<<report;return error.isEmpty()?0:1;}
 if(!db.lastError().isEmpty())QMessageBox::warning(nullptr,"Base Oracle incomplète",db.lastError());
 AppController controller(false);controller.start();return app.exec();
}
