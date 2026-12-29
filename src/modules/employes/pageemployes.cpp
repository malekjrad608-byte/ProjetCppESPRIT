#include "pageemployes.h"
#include "gestionemployes.h"
#include "employe.h"
#include "connection.h"
#include "arduinorfid.h"
#include "pointage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QList>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QIcon>
#include <QFrame>
#include <QPixmap>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QFileDialog>
#include <QStyle>
#include <QDateEdit>
#include <QFormLayout>
#include <QTextDocument>
#include <QTextCursor>
#include <QPrinter>
#include "pdfhelper.h"
#include <QPageSize>
#include <QPageLayout>
#include <QMarginsF>
#include <QFileInfo>
#include <QDir>
#include <QDate>
#include <QDateTime>
#include <QInputDialog>
#include <QSerialPortInfo>
#include <QTimer>
#include <QStringList>
#include <QSqlQuery>
#include <QSqlError>
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QDebug>

// ==================== Constructeur ====================
PageEmployes::PageEmployes(QWidget *parent) : QWidget(parent)
{
    setObjectName("pageEmployesModule");
    QFile style(":/employes/style.qss");
    if (style.open(QFile::ReadOnly | QFile::Text))
        setStyleSheet(QString::fromUtf8(style.readAll()));

    // Cree le fichier d'historique RFID des le lancement, meme avant le premier badge.
    initialiserFichierHistoriqueRFID();

    // Au demarrage, exporte tous les employes deja presents dans Oracle.
    // Les operations CRUD resynchronisent ensuite le meme fichier automatiquement.
    QString erreurExportEmployes;
    if (!Employe::synchroniserFichierHistorique(&erreurExportEmployes))
        qWarning() << "Historique employes: synchronisation initiale impossible:" << erreurExportEmployes;

    QVBoxLayout *zone = new QVBoxLayout(this);
    zone->setContentsMargins(0, 0, 0, 0);
    zone->setSpacing(0);
    zone->addWidget(creerTopBar());
    m_gestionEmployes = new GestionEmployes;
    zone->addWidget(m_gestionEmployes, 1);
}

void PageEmployes::actualiser()
{
    if (!m_gestionEmployes)
        return;
    m_gestionEmployes->actualiserStats();
    if (Connection::createInstance().schemaEmployesOk())
        m_gestionEmployes->rafraichir();
}

void PageEmployes::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (event->spontaneous())
        return;
    // differe : la page precedente (LCD de Locaux) libere d'abord le port serie
    QTimer::singleShot(0, this, [this] {
        if (!isVisible() || m_arduino.getserial()->isOpen())
            return;
        m_bufferArduino.clear();
        if (m_arduino.connect_arduino(m_portChoisi) == 0)
            connect(m_arduino.getserial(), &QSerialPort::readyRead,
                    this, &PageEmployes::lireDepuisArduino, Qt::UniqueConnection);
        rafraichirStatutArduino();
    });
}

void PageEmployes::hideEvent(QHideEvent *event)
{
    if (!event->spontaneous()) {
        disconnect(m_arduino.getserial(), &QSerialPort::readyRead,
                   this, &PageEmployes::lireDepuisArduino);
        m_arduino.close_arduino();
        rafraichirStatutArduino();
    }
    QWidget::hideEvent(event);
}

// ==================== TOP BAR ====================
QFrame *PageEmployes::creerTopBar()
{
    QFrame *bar = new QFrame;
    bar->setObjectName("topBar");
    bar->setFixedHeight(56);

    QHBoxLayout *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(30, 0, 30, 0);
    layout->setSpacing(15);

    layout->addStretch();

    QPushButton *btnDemo = new QPushButton("Données de démonstration");
    btnDemo->setObjectName("btnDemo");
    btnDemo->setMinimumHeight(40);
    btnDemo->setCursor(Qt::PointingHandCursor);
    connect(btnDemo, &QPushButton::clicked, this, [this]() {
        if (QMessageBox::question(this, "Données de démonstration",
                "Ajouter les employés de démonstration manquants ?\n\n"
                "Les employés existants ne seront ni supprimés ni modifiés.",
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;

        struct DemoEmployee {
            QString nom, prenom, cin, naissance, email, telephone, poste, date, competences;
            double charge;
        };
        const QList<DemoEmployee> demos = {
            {"Ben Ali", "Sami", "09100001", "1985-04-12", "sami@aniworld.tn", "+216 20 111 111", "Vétérinaire", "2020-01-15", "Soins, Chirurgie, Diagnostic", 30},
            {"Trabelsi", "Amine", "09100002", "1990-08-23", "amine@aniworld.tn", "+216 20 222 222", "Assistant(e) vétérinaire", "2021-03-10", "Soins, Vaccination", 28},
            {"Mansouri", "Youssef", "09100003", "1993-01-30", "youssef@aniworld.tn", "+216 20 333 333", "Auxiliaire vétérinaire", "2022-06-01", "Toilettage, Soins", 20},
            {"Karoui", "Lina", "09100004", "1988-11-05", "lina@aniworld.tn", "+216 20 444 444", "Secrétaire / Réceptionniste", "2019-09-20", "Accueil, Réservation", 25},
            {"Gharbi", "Sarra", "09100005", "1995-06-17", "sarra@aniworld.tn", "+216 20 555 555", "Agent d'entretien", "2023-02-05", "Nettoyage", 22},
            {"Jelassi", "Nour", "09100006", "1997-03-09", "nour@aniworld.tn", "+216 20 666 666", "Aide aux soins animaliers", "2023-07-12", "Soins, Alimentation", 24}
        };

        int ajoutes = 0;
        for (const DemoEmployee &d : demos) {
            // Les requetes sont dans le modele Employe (architecture Modele-Vue)
            if (Employe::existeCourriel(d.email)) continue;

            Employe e;
            e.setNom(d.nom);
            e.setPrenom(d.prenom);
            e.setCourriel(d.email);
            e.setCin(d.cin);
            e.setDateNaiss(QDate::fromString(d.naissance, "yyyy-MM-dd"));
            e.setTypeContrat("CDI");
            e.setSalaire(1200);
            e.setTel(d.telephone);
            e.setPoste(d.poste);
            e.setDateEmbauche(QDate::fromString(d.date, "yyyy-MM-dd"));
            e.setDisponible(true);
            e.setCharge(d.charge);
            e.setDispoRepos(35);
            e.setCompetences(d.competences);

            QString erreur;
            if (!e.ajouter(&erreur)) {
                QMessageBox::critical(this, "Erreur", "Ajout de démonstration impossible : " + erreur);
                return;
            }
            ++ajoutes;
        }
        QMessageBox::information(this, "Données de démonstration",
            ajoutes == 0 ? "Les employés de démonstration sont déjà présents. Aucune donnée n'a été modifiée."
                         : QString("%1 employé(s) de démonstration ajouté(s). Les données existantes ont été conservées.").arg(ajoutes));
    });
    layout->addWidget(btnDemo);

    QPushButton *btnFichier = new QPushButton("Fichier");
    btnFichier->setObjectName("btnFichier");
    btnFichier->setMinimumHeight(40);
    btnFichier->setMinimumWidth(120);
    btnFichier->setCursor(Qt::PointingHandCursor);

    QMenu *menuFichier = new QMenu(this);
    menuFichier->setStyleSheet(
        "QMenu {"
        "  background-color: #FFFFFF;"
        "  border: 2px solid #D7E9ED;"
        "  border-radius: 12px;"
        "  padding: 8px;"
        "}"
        "QMenu::item {"
        "  padding: 12px 28px 12px 18px;"
        "  border-radius: 8px;"
        "  font-size: 13px;"
        "  color: #1E3A42;"
        "  font-weight: 600;"
        "}"
        "QMenu::item:selected {"
        "  background-color: #EEF7FA;"
        "  color: #1E5A68;"
        "}"
        "QMenu::separator {"
        "  height: 1px;"
        "  background-color: #D7E9ED;"
        "  margin: 6px 10px;"
        "}"
        );

    QAction *actEnregistrer = menuFichier->addAction("💾   Enregistrer / vérifier les données");
    connect(actEnregistrer, &QAction::triggered, this, [this]() {
        // Une seule connexion (Singleton) : on lui demande si Oracle repond reellement
        Connection &cnx = Connection::createInstance();
        if (!cnx.isConnected()) {
            QMessageBox::critical(this, "Enregistrement impossible",
                                  "La base de données n'est pas accessible. Aucune confirmation d'enregistrement ne peut être donnée.\n\n" + cnx.lastError());
            return;
        }
        // Oracle (QODBC) : validation automatique (autocommit) apres chaque requete.
        QMessageBox::information(this, "Données enregistrées",
                                 "✅ Connexion Oracle active. Les ajouts, modifications et suppressions sont enregistrés automatiquement dans la base.\n\nBase : " + cnx.databaseName() + " (utilisateur " + cnx.userName() + ")");
    });

    menuFichier->addSeparator();

    QAction *actAttestation = menuFichier->addAction("📝   Générer une attestation de congé (PDF)");
    connect(actAttestation, &QAction::triggered, this, [this]() {
        QDialog dlg(this);
        dlg.setWindowTitle("Attestation de congé");
        dlg.setMinimumWidth(490);
        QVBoxLayout *dialogLayout = new QVBoxLayout(&dlg);
        dialogLayout->setContentsMargins(24, 24, 24, 24);
        dialogLayout->setSpacing(14);
        QLabel *titre = new QLabel("📝 Attestation de congé");
        titre->setStyleSheet("font-size: 20px; font-weight: bold; color: #225A64; background: transparent;");
        dialogLayout->addWidget(titre);
        QFormLayout *form = new QFormLayout;
        form->setSpacing(12);
        QComboBox *employe = new QComboBox;
        const QList<Employe> tousEmployes = Employe::afficherTous();
        for (const Employe &emp : tousEmployes) {
            const QString label = emp.getPrenom() + " " + emp.getNom() + " — " + emp.getPoste();
            employe->addItem(label, emp.getId());
        }
        employe->setMinimumHeight(40);
        form->addRow("Employé", employe);
        QDateEdit *dateDebut = new QDateEdit(QDate::currentDate());
        dateDebut->setCalendarPopup(true);
        dateDebut->setDisplayFormat("dd/MM/yyyy");
        dateDebut->setMinimumHeight(40);
        form->addRow("Début du congé", dateDebut);
        QDateEdit *dateFin = new QDateEdit(QDate::currentDate().addDays(7));
        dateFin->setCalendarPopup(true);
        dateFin->setDisplayFormat("dd/MM/yyyy");
        dateFin->setMinimumHeight(40);
        form->addRow("Fin du congé", dateFin);
        QComboBox *typeConge = new QComboBox;
        typeConge->addItems({"Congé annuel", "Congé exceptionnel", "Autre congé"});
        typeConge->setMinimumHeight(40);
        form->addRow("Type de congé", typeConge);
        dialogLayout->addLayout(form);
        QLabel *info = new QLabel("Le document PDF sera créé à l'emplacement choisi.");
        info->setStyleSheet("color: #657B80; background: transparent;");
        dialogLayout->addWidget(info);
        QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Save)->setText("Créer le PDF");
        buttons->button(QDialogButtonBox::Save)->setMinimumHeight(42);
        buttons->button(QDialogButtonBox::Cancel)->setMinimumHeight(42);
        connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        dialogLayout->addWidget(buttons);
        if (employe->count() == 0) {
            buttons->button(QDialogButtonBox::Save)->setEnabled(false);
            QMessageBox::warning(&dlg, "Aucun employé", "Ajoutez d'abord un employé avant de créer une attestation.");
        }
        if (dlg.exec() != QDialog::Accepted) return;
        if (dateFin->date() < dateDebut->date()) {
            QMessageBox::warning(this, "Dates invalides", "La fin du congé doit être égale ou postérieure au début.");
            return;
        }

        const int id = employe->currentData().toInt();
        Employe emp;
        if (!Employe::charger(id, emp)) {
            QMessageBox::critical(this, "Erreur", "Impossible de charger les informations de l'employé.");
            return;
        }
        const QString nomComplet = emp.getPrenom() + " " + emp.getNom();
        const QString poste = emp.getPoste();
        const QString dateEmbauche = emp.getDateEmbauche().toString("dd/MM/yyyy");
        QString fichier = QFileDialog::getSaveFileName(this, "Enregistrer l'attestation de congé",
            QString("Attestation_conge_%1.pdf").arg(nomComplet.simplified().replace(' ', '_')),
            "Fichiers PDF (*.pdf)");
        if (fichier.isEmpty()) return;
        if (!fichier.endsWith(".pdf", Qt::CaseInsensitive)) fichier += ".pdf";

        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(fichier);
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageMargins(QMarginsF(22, 22, 22, 22), QPageLayout::Millimeter);
        QTextDocument document;
        const QString logoHtml = logoPdfHtml(document);
        document.setHtml((QString(
            "<html><body style='font-family:Arial,sans-serif;color:#263B42;'>")
            + logoHtml + QString(
            "<div style='text-align:center;color:#225A64;font-size:13pt;font-weight:bold;'>ANIWORLD — CENTRE DE SOINS</div>"
            "<hr style='border:1px solid #7FB8C4;'>"
            "<h1 style='text-align:center;color:#225A64;margin-top:45px;'>ATTESTATION DE CONGÉ</h1>"
            "<p style='margin-top:35px;font-size:12pt;line-height:1.8;'>"
            "Nous attestons par la présente que <b>%1</b>, occupant le poste de <b>%2</b>"
            "%3, bénéficie d'un congé de type <b>%4</b>, pour la période du <b>%5</b> au <b>%6</b>."
            "</p><p style='margin-top:20px;'>Cette attestation est délivrée pour servir et valoir ce que de droit.</p>"
            "<p style='margin-top:65px;text-align:right;'>Fait le %7<br><br>Signature et cachet du responsable</p>"
            "</body></html>"))
            .arg(nomComplet.toHtmlEscaped(), poste.toHtmlEscaped(),
                 dateEmbauche.isEmpty() ? QString() : QString(" (embauché(e) le <b>%1</b>)").arg(dateEmbauche),
                 typeConge->currentText().toHtmlEscaped(),
                 dateDebut->date().toString("dd/MM/yyyy"), dateFin->date().toString("dd/MM/yyyy"),
                 QDate::currentDate().toString("dd/MM/yyyy")));
        document.print(&printer);
        if (QFileInfo::exists(fichier) && QFileInfo(fichier).size() > 0) {
            QMessageBox::information(this, "Attestation créée", "✅ Attestation de congé PDF créée :\n" + fichier);
        } else {
            QMessageBox::critical(this, "Échec de création", "Le PDF n'a pas pu être créé. Vérifiez les droits d'écriture du dossier.");
        }
    });


    btnFichier->setMenu(menuFichier);
    layout->addWidget(btnFichier);

    // ---- Badge statut Arduino / RFID ----
    m_btnRFID = new QPushButton;
    m_btnRFID->setObjectName("btnRFIDStatus");
    m_btnRFID->setMinimumHeight(34);
    m_btnRFID->setCursor(Qt::PointingHandCursor);
    m_btnRFID->setToolTip("Cliquez pour connecter ou changer le port serie Arduino");
    connect(m_btnRFID, &QPushButton::clicked,
            this, &PageEmployes::choisirPortArduino);

    rafraichirStatutArduino();     // la connexion se fait dans showEvent()
    layout->addWidget(m_btnRFID);

    return bar;
}

// ==================== RFID / ARDUINO ====================
QString PageEmployes::cheminFichierBadges() const
{
    // Le fichier local est place a cote de ANIWORLD.exe.
    return QCoreApplication::applicationDirPath() + QLatin1String("/badges.csv");
}

QString PageEmployes::cheminFichierHistoriqueRFID() const
{
    // Historique local, place a cote de ANIWORLD.exe (aucune ecriture Oracle).
    return QCoreApplication::applicationDirPath() + QLatin1String("/historique_rfid.csv");
}

void PageEmployes::initialiserFichierHistoriqueRFID() const
{
    const QString chemin = cheminFichierHistoriqueRFID();
    QFile fichier(chemin);

    // Ne jamais ecraser un historique deja rempli.
    if (fichier.exists() && fichier.size() > 0)
        return;

    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Append)) {
        qWarning() << "RFID: impossible de creer l'historique local" << chemin
                   << fichier.errorString();
        return;
    }

    // CSV UTF-8 avec BOM, compatible avec une ouverture dans Excel.
    fichier.write("\xEF\xBB\xBF");
    fichier.write("Date_Heure;UID;ID_EMP;Prenom;Nom;Poste;Resultat;Details\r\n");
    fichier.flush();
    fichier.close();
}

void PageEmployes::enregistrerHistoriqueBadge(const QString &uid,
                                             const QString &resultat,
                                             int idEmploye,
                                             const QString &prenom,
                                             const QString &nom,
                                             const QString &poste,
                                             const QString &details) const
{
    initialiserFichierHistoriqueRFID();
    const QString chemin = cheminFichierHistoriqueRFID();
    QFile fichier(chemin);

    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Append)) {
        qWarning() << "RFID: impossible d'ouvrir l'historique local" << chemin
                   << fichier.errorString();
        return;
    }

    auto valeurCsv = [](const QString &valeur) {
        QString resultatCsv = valeur;
        resultatCsv.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QStringLiteral("\"") + resultatCsv + QStringLiteral("\"");
    };

    const QStringList champs = {
        valeurCsv(QDateTime::currentDateTime().toString("dd/MM/yyyy HH:mm:ss")),
        valeurCsv(uid),
        valeurCsv(idEmploye > 0 ? QString::number(idEmploye) : QString()),
        valeurCsv(prenom),
        valeurCsv(nom),
        valeurCsv(poste),
        valeurCsv(resultat),
        valeurCsv(details)
    };

    const QByteArray ligne = (champs.join(QLatin1Char(';')) + QStringLiteral("\r\n")).toUtf8();
    if (fichier.write(ligne) != ligne.size()) {
        qWarning() << "RFID: ecriture incomplete de l'historique local" << chemin
                   << fichier.errorString();
    }
    fichier.flush();
    fichier.close();
}

void PageEmployes::rafraichirStatutArduino()
{
    if (!m_btnRFID)
        return;

    const bool connected = m_arduino.getserial()
                           && m_arduino.getserial()->isOpen();
    const QString port = m_arduino.getarduino_port_name();

    m_btnRFID->setText(connected
                       ? QString("● RFID connecté (%1)").arg(port)
                       : QString("● RFID non connecté"));
    m_btnRFID->setToolTip(connected
                          ? QString("Lecteur RFID prêt sur %1 — cliquez pour changer de port").arg(port)
                          : "Arduino non connecté — cliquez pour choisir un port COM");
    m_btnRFID->setProperty("connected", connected);
    m_btnRFID->style()->unpolish(m_btnRFID);
    m_btnRFID->style()->polish(m_btnRFID);
}

void PageEmployes::choisirPortArduino()
{
    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    if (ports.isEmpty()) {
        QMessageBox::warning(this, "Arduino / RFID",
            "Aucun port série n'est détecté.\n\n"
            "Branchez l'Arduino avec un câble USB de données, puis réessayez.\n"
            "Le simulateur Wokwi ouvert dans un navigateur ne crée pas directement un port COM.");
        rafraichirStatutArduino();
        return;
    }

    QStringList choix;
    for (const QSerialPortInfo &info : ports) {
        QString description = info.portName();
        if (!info.description().trimmed().isEmpty())
            description += " — " + info.description();
        choix << description;
    }

    bool ok = false;
    const QString selected = QInputDialog::getItem(
        this, "Connexion Arduino", "Choisir le port série de l'Arduino :",
        choix, 0, false, &ok);

    if (!ok || selected.isEmpty())
        return;

    const int index = choix.indexOf(selected);
    if (index < 0 || index >= ports.size())
        return;

    disconnect(m_arduino.getserial(), &QSerialPort::readyRead,
               this, &PageEmployes::lireDepuisArduino);
    m_arduino.close_arduino();

    const int ret = m_arduino.connect_arduino(ports.at(index).portName());
    if (ret == 0) {
        m_portChoisi = ports.at(index).portName();
        m_bufferArduino.clear();
        connect(m_arduino.getserial(), &QSerialPort::readyRead,
                this, &PageEmployes::lireDepuisArduino);
        rafraichirStatutArduino();
        QMessageBox::information(this, "Arduino connecté",
            QString("La liaison série avec Arduino est active sur %1.\n"
                    "Vitesse : 9600 bauds.\n\n"
                    "Vous pouvez maintenant présenter un badge RFID.")
                .arg(m_arduino.getarduino_port_name()));
    } else {
        rafraichirStatutArduino();
        const QString detail = (ret == -1)
            ? QString("Le port choisi n'est plus disponible.")
            : QString("Impossible d'ouvrir le port série : %1\n\n"
                      "Fermez le Moniteur Série Arduino et réessayez.")
                  .arg(m_arduino.getserial()->errorString());
        QMessageBox::critical(this, "Connexion Arduino impossible", detail);
    }
}

void PageEmployes::lireDepuisArduino()
{
    m_bufferArduino += m_arduino.read_from_arduino();

    // Une ligne complete se termine par LF. On garde les fragments incomplets.
    int positionFin = -1;
    while ((positionFin = m_bufferArduino.indexOf('\n')) >= 0) {
        QByteArray ligne = m_bufferArduino.left(positionFin);
        m_bufferArduino.remove(0, positionFin + 1);
        traiterLigneArduino(QString::fromUtf8(ligne).trimmed());
    }

    // Protection si un appareil envoie une ligne incorrecte sans retour a la ligne.
    if (m_bufferArduino.size() > 2048)
        m_bufferArduino.clear();
}

void PageEmployes::traiterLigneArduino(const QString &ligne)
{
    const QString texte = ligne.trimmed();
    QString uidBrut;

    if (texte.startsWith("UID:", Qt::CaseInsensitive)) {
        uidBrut = texte.mid(4).trimmed();
    } else if (texte.startsWith("UID =", Qt::CaseInsensitive)) {
        // Compatibilite avec le sketch initial fourni dans le lien Wokwi.
        uidBrut = texte.mid(5).trimmed();
    } else {
        return; // READY, resultat Arduino ou messages de diagnostic.
    }

    QString uid = uidBrut.toUpper();
    uid.remove(QRegularExpression("[^0-9A-F]"));
    if (uid.isEmpty())
        return;

    if (m_btnRFID)
        m_btnRFID->setToolTip(QString("Arduino connecté — dernier UID lu : %1").arg(uid));

    // Formulaire employe ouvert : le badge sert a affecter la carte a l'employe.
    if (m_gestionEmployes && m_gestionEmployes->recevoirBadge(uid))
        return;

    verifierBadge(uid);
}

bool PageEmployes::trouverIdEmployeDuBadge(const QString &uid, int *idEmploye) const
{
    if (!idEmploye)
        return false;

    // 1) Carte affectee dans Oracle (colonne EMPLOYER.UID_BADGE, via le formulaire employe)
    Connection &cnx = Connection::createInstance();
    if (cnx.isConnected() && Employe::colonneCarteDisponible()) {
        bool requeteOk = false;
        const int id = Employe::idEmployeParCarte(uid, &requeteOk);
        if (requeteOk && id > 0) {
            *idEmploye = id;
            return true;
        }
    }

    // 2) Ancienne association locale badges.csv (compatibilite)
    const QString chemin = cheminFichierBadges();
    QFile fichier(chemin);

    // Premiere execution : creer un modele local vide, sans toucher a Oracle.
    if (!fichier.exists()) {
        if (fichier.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream sortie(&fichier);
            sortie << "# Association locale des badges RFID (ce fichier ne modifie pas Oracle)\n";
            sortie << "# Format : UID;ID_EMP\n";
            sortie << "# Exemple de format uniquement : 01020304;1\n";
            fichier.close();
        }
        return false;
    }

    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QTextStream entree(&fichier);
    while (!entree.atEnd()) {
        QString ligne = entree.readLine().trimmed();
        if (ligne.isEmpty() || ligne.startsWith('#'))
            continue;

        const QStringList champs =
            ligne.split(QRegularExpression("[;,]"), Qt::SkipEmptyParts);
        if (champs.size() < 2)
            continue;

        QString uidFichier = champs.at(0).trimmed().toUpper();
        uidFichier.remove(QRegularExpression("[^0-9A-F]"));

        bool idOk = false;
        const int id = champs.at(1).trimmed().toInt(&idOk);
        if (idOk && id > 0 && uidFichier == uid) {
            *idEmploye = id;
            fichier.close();
            return true;
        }
    }

    fichier.close();
    return false;
}

void PageEmployes::verifierBadge(const QString &uid)
{
    int idEmploye = 0;
    if (!trouverIdEmployeDuBadge(uid, &idEmploye)) {
        enregistrerHistoriqueBadge(uid, "REFUSE", 0, QString(), QString(), QString(),
                                   "Badge inconnu ou non associe a un employe");

        if (m_arduino.getserial() && m_arduino.getserial()->isOpen())
            m_arduino.write_to_arduino("DENIED\n");

        QMessageBox::warning(this, "Badge refusé",
            QString("⛔ Badge inconnu ou non associé à un employé.\n\n"
                    "UID détecté : %1\n\n"
                    "Pour associer ce badge : Employés → Modifier l'employé → "
                    "champ « Carte RFID », puis passez le badge sur le lecteur.")
                .arg(uid));
        return;
    }

    // La connexion Oracle est verifiee avant la requete. Aucune ecriture SQL n'est faite.
    Connection &cnx = Connection::createInstance();
    if (!cnx.isConnected() && !cnx.createConnection()) {
        enregistrerHistoriqueBadge(uid, "ERREUR", idEmploye, QString(), QString(), QString(),
                                   "Oracle indisponible : verification impossible. " + cnx.lastError());

        if (m_arduino.getserial() && m_arduino.getserial()->isOpen())
            m_arduino.write_to_arduino("DENIED\n");

        QMessageBox::critical(this, "Vérification impossible",
            "Oracle n'est pas accessible. Le badge ne peut pas être confirmé.\n\n"
            + cnx.lastError());
        return;
    }

    QSqlQuery query;
    query.prepare("SELECT id_emp, prenom, nom, poste, disponible "
                  "FROM employer WHERE id_emp = :id_emp");
    query.bindValue(":id_emp", idEmploye);

    if (!query.exec()) {
        const QString erreur = query.lastError().text();
        query.finish();
        enregistrerHistoriqueBadge(uid, "ERREUR", idEmploye, QString(), QString(), QString(),
                                   "Erreur de lecture Oracle : " + erreur);

        if (m_arduino.getserial() && m_arduino.getserial()->isOpen())
            m_arduino.write_to_arduino("DENIED\n");

        QMessageBox::critical(this, "Erreur Oracle",
            "Impossible de vérifier le badge dans Oracle.\n\n" + erreur);
        return;
    }

    if (!query.next()) {
        query.finish();
        enregistrerHistoriqueBadge(uid, "REFUSE", idEmploye, QString(), QString(), QString(),
                                   "Aucun employe enregistre avec cet ID_EMP dans Oracle");

        if (m_arduino.getserial() && m_arduino.getserial()->isOpen())
            m_arduino.write_to_arduino("DENIED\n");

        QMessageBox::warning(this, "Badge refusé",
            QString("⛔ Aucun employé enregistré avec ID_EMP = %1.\n"
                    "UID : %2")
                .arg(idEmploye).arg(uid));
        return;
    }

    const QString prenom = query.value(1).toString();
    const QString nom = query.value(2).toString();
    const QString poste = query.value(3).toString();
    const bool disponible = query.value(4).toInt() == 1;
    query.finish();

    // Passage du badge = pointage : 1er passage = entree, passage suivant = sortie.
    Pointage::Resultat pointage;
    QString erreurPointage;
    if (!Pointage::enregistrerPassage(idEmploye, prenom, nom, poste, &pointage, &erreurPointage)) {
        enregistrerHistoriqueBadge(uid, "ERREUR", idEmploye, prenom, nom, poste,
                                   "Badge reconnu mais pointage impossible : " + erreurPointage);

        if (m_arduino.getserial() && m_arduino.getserial()->isOpen())
            m_arduino.write_to_arduino("DENIED\n");

        QMessageBox::critical(this, "Pointage impossible",
            QString("Badge reconnu (%1 %2), mais l'heure n'a pas pu être enregistrée.\n\n"
                    "Si le fichier pointages.csv est ouvert dans Excel, fermez-le "
                    "puis repassez le badge.\n\n%3")
                .arg(prenom, nom, erreurPointage));
        return;
    }

    if (m_arduino.getserial() && m_arduino.getserial()->isOpen())
        m_arduino.write_to_arduino("OK\n");

    // Meme badge relu juste apres : le passage est deja enregistre.
    if (pointage.type == Pointage::Type::Ignore)
        return;

    // Le statut suit la presence : entree -> disponible, sortie -> indisponible.
    const bool entree = pointage.type == Pointage::Type::Entree;
    QString erreurStatut;
    if (disponible != entree)
        Employe::basculerDisponibilite(idEmploye, nullptr, &erreurStatut);

    QString details = entree
        ? "Entree a " + pointage.entree.toString("HH:mm:ss")
        : "Sortie a " + pointage.sortie.toString("HH:mm:ss")
              + ", duree " + Pointage::formaterDuree(pointage.dureeSecondes);
    if (!erreurStatut.isEmpty())
        details += " ; mise a jour de DISPONIBLE impossible : " + erreurStatut;
    enregistrerHistoriqueBadge(uid, "ACCEPTE", idEmploye, prenom, nom, poste, details);

    // La liste des employes et le panneau de detail affichent le nouvel etat.
    if (m_gestionEmployes)
        m_gestionEmployes->rafraichir();

    QString message = QString("Employé : %1 %2\nPoste : %3\n\n").arg(prenom, nom, poste);
    if (entree) {
        message += "🟢 Heure d'entrée : " + pointage.entree.toString("dd/MM/yyyy HH:mm:ss");
        if (pointage.entreeOubliee.isValid())
            message += "\n\n⚠️ La sortie du "
                       + pointage.entreeOubliee.toString("dd/MM/yyyy")
                       + " n'a pas été badgée : ces heures ne sont pas comptées.";
    } else {
        message += "🟢 Heure d'entrée : " + pointage.entree.toString("dd/MM/yyyy HH:mm:ss")
                   + "\n🔴 Heure de sortie : " + pointage.sortie.toString("dd/MM/yyyy HH:mm:ss")
                   + "\n\n⏱️ Temps travaillé : " + Pointage::formaterDuree(pointage.dureeSecondes)
                   + "\nTotal de la journée : " + Pointage::formaterDuree(pointage.totalJourSecondes);
    }
    if (!erreurStatut.isEmpty())
        message += "\n\n⚠️ Le statut Disponible n'a pas pu être changé dans Oracle : " + erreurStatut;

    QMessageBox::information(this, entree ? "Entrée enregistrée" : "Sortie enregistrée", message);
}
