#include "coldchain.h"

#include <QLocale>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QTimer>
#include <QDebug>
#include "medicalrecord.h"

#ifdef HAVE_SERIALPORT
#include <QSerialPort>
#include <QSerialPortInfo>
#endif

ColdChain *ColdChain::instance()
{
    static ColdChain *c = new ColdChain(nullptr);
    return c;
}

ColdChain::ColdChain(QObject *parent) : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(4000);                         // toutes les 4 secondes
    connect(m_timer, &QTimer::timeout, this, &ColdChain::toutesLes4Secondes);
    m_timer->start();
}

void ColdChain::toutesLes4Secondes()
{
    connexionAuto();
    enregistrer();
}

// Arduino branché en USB : on ouvre son port tout seul (sans passer par la fenêtre Frigo)
void ColdChain::connexionAuto()
{
#ifdef HAVE_SERIALPORT
    if (connecte() || m_simulation)
        return;
    const auto infos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &i : infos) {
        const quint16 v = i.vendorIdentifier();
        const QString d = i.description() + " " + i.manufacturer();
        // vrai Arduino (2341/2A03), clones CH340 (1A86), FTDI (0403), CP210x (10C4)
        if (v == 0x2341 || v == 0x2A03 || v == 0x1A86 || v == 0x0403 || v == 0x10C4
            || d.contains("Arduino", Qt::CaseInsensitive) || d.contains("CH340", Qt::CaseInsensitive)) {
            QString err;
            if (connecter(i.portName(), QString(), &err))
                qDebug() << "[Arduino] connecté sur" << i.portName();
            else
                qDebug() << "[Arduino]" << err << "(Moniteur série d'Arduino IDE ouvert ?)";
            return;
        }
    }
#endif
}

bool ColdChain::serialDisponible()
{
#ifdef HAVE_SERIALPORT
    return true;
#else
    return false;
#endif
}

QStringList ColdChain::ports()
{
    QStringList out;
#ifdef HAVE_SERIALPORT
    const auto infos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &i : infos)
        out << i.portName();
#endif
    return out;
}

bool ColdChain::connecte() const
{
#ifdef HAVE_SERIALPORT
    return m_in && m_in->isOpen();
#else
    return false;
#endif
}

bool ColdChain::connecter(const QString &portCapteur, const QString &portAlarme, QString *erreur)
{
#ifdef HAVE_SERIALPORT
    deconnecter();
    auto ouvrir = [](const QString &nom, QString *err) -> QSerialPort * {
        auto *p = new QSerialPort(nom);
        p->setBaudRate(9600);
        p->setDataBits(QSerialPort::Data8);
        p->setParity(QSerialPort::NoParity);
        p->setStopBits(QSerialPort::OneStop);
        if (!p->open(QIODevice::ReadWrite)) {
            if (err) *err = QString("Impossible d'ouvrir %1 : %2").arg(nom, p->errorString());
            delete p;
            return nullptr;
        }
        return p;
    };
    QString err;
    m_in = ouvrir(portCapteur, &err);
    if (!m_in) {
        m_erreur = err;
        if (erreur) *erreur = err;
        emit changed();
        return false;
    }
    connect(m_in, &QSerialPort::readyRead, this, &ColdChain::lireDonnees);
    if (!portAlarme.isEmpty() && portAlarme != portCapteur) {
        m_out = ouvrir(portAlarme, &err);
        if (!m_out) {                          // l'alarme est facultative : on garde le capteur
            m_erreur = err;
            if (erreur) *erreur = err;
        }
    }
    m_simulation = false;
    m_source = "Arduino " + portCapteur;
    m_erreur.clear();
    emit changed();
    return true;
#else
    Q_UNUSED(portCapteur) Q_UNUSED(portAlarme)
    const QString msg = "Le module Qt SerialPort n'est pas installé dans ce kit Qt : utilisez la simulation, "
                        "ou installez « Qt Serial Port » avec Qt Maintenance Tool puis recompilez.";
    m_erreur = msg;
    if (erreur) *erreur = msg;
    emit changed();
    return false;
#endif
}

void ColdChain::deconnecter()
{
#ifdef HAVE_SERIALPORT
    for (QSerialPort **p : { &m_in, &m_out }) {
        if (*p) {
            (*p)->close();
            (*p)->deleteLater();
            *p = nullptr;
        }
    }
    m_tampon.clear();
#endif
    emit changed();
}

void ColdChain::lireDonnees()
{
#ifdef HAVE_SERIALPORT
    if (!m_in)
        return;
    m_tampon += m_in->readAll();
    int nl;
    while ((nl = m_tampon.indexOf('\n')) >= 0) {
        const QString ligne = QString::fromUtf8(m_tampon.left(nl)).trimmed();
        m_tampon.remove(0, nl + 1);
        if (!ligne.isEmpty())
            traiterLigne(ligne, m_source);
    }
#endif
}

void ColdChain::traiterLigne(const QString &ligne, const QString &source)
{
    if (ligne.startsWith("T:")) {
        bool ok = false;
        const double t = ligne.mid(2).replace(',', '.').toDouble(&ok);
        if (ok && t > -60 && t < 100)           // valeurs absurdes ignorées
            nouvelleMesure(t, source);
    } else if (ligne == "B:SIL") {
        silence();
    } else if (ligne == "P:1" || ligne == "P:0") {
        m_porte = (ligne == "P:1");
        emit changed();
    } else if (ligne.startsWith("E:")) {
        m_erreur = "Capteur de température débranché";
        m_etat = Inconnu;
        emit changed();
    }
}

void ColdChain::simuler(double temperature)
{
    m_simulation = true;
    m_source = "Simulation";
    m_erreur.clear();
    nouvelleMesure(temperature, "Simulation");
}

void ColdChain::simulerPorte(bool ouverte)
{
    m_porte = ouverte;
    emit changed();
}

void ColdChain::silence()
{
    m_silence = true;
    envoyer("S");
    emit changed();
}

void ColdChain::nouvelleMesure(double t, const QString &source)
{
    const Etat ancien = m_etat;
    m_temperature = t;
    m_derniere = QDateTime::currentDateTime();
    m_source = source;
    m_erreur.clear();
    m_etat = (t < kMin || t > kMax) ? Danger : Normal;

    if (m_etat == Danger && ancien != Danger) {
        m_silence = false;                      // nouvelle alerte : le buzzer peut sonner à nouveau
        envoyer("A");
    } else if (m_etat == Normal && ancien != Normal) {
        m_silence = false;
        envoyer("N");
    }
    envoyer("L:Frigo " + QLocale(QLocale::C).toString(t, 'f', 1) + "C");

    FridgeReading r;
    r.date = m_derniere;
    r.temperature = t;
    r.etat = m_etat == Danger ? "Danger" : "Normal";
    r.porteOuverte = m_porte;
    r.source = source;
    m_historique.prepend(r);
    while (m_historique.size() > 200)
        m_historique.removeLast();

    // l'écriture dans Oracle se fait toutes les 4 s (toutesLes4Secondes), avec la dernière mesure
    emit changed();
    if ((ancien == Danger) != (m_etat == Danger))
        emit alerte(m_etat == Danger);
}

void ColdChain::envoyer(const QString &ordre)
{
#ifdef HAVE_SERIALPORT
    QSerialPort *p = m_out ? m_out : m_in;
    if (p && p->isOpen())
        p->write((ordre + "\n").toUtf8());
#else
    Q_UNUSED(ordre)
#endif
}

QString ColdChain::badge() const
{
    if (m_etat == Inconnu)
        return QString::fromUtf8("Frigo vaccins : —");
    return QString::fromUtf8("Frigo vaccins : %1 °C").arg(QLocale(QLocale::French).toString(m_temperature, 'f', 1));
}

QString ColdChain::messageAlerte() const
{
    if (m_etat != Danger)
        return QString();
    return QString::fromUtf8("🧊 Frigo hors plage (%1 °C, plage %2-%3 °C%4) : vérifiez les vaccins avant de les administrer.")
        .arg(QLocale(QLocale::French).toString(m_temperature, 'f', 1))
        .arg(int(kMin)).arg(int(kMax))
        .arg(m_simulation ? QString::fromUtf8(" — SIMULATION") : QString());
}

// ---------------------------------------------------------------- Oracle : MEDICAL.TEMPERATURE
void ColdChain::verifierOracle()
{
    m_oracle = false;
    m_erreurOracle.clear();
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isValid() || !db.isOpen()) {
        m_erreurOracle = "Base Oracle non connectée";
        return;
    }
    QSqlQuery q(db);
    if (!q.exec("SELECT COUNT(*) FROM USER_TAB_COLUMNS WHERE TABLE_NAME = 'MEDICAL' AND COLUMN_NAME = 'TEMPERATURE'")
        || !q.next()) {
        m_erreurOracle = q.lastError().text();
        return;
    }
    m_oracle = q.value(0).toInt() > 0;
    if (!m_oracle)
        m_erreurOracle = "Colonne TEMPERATURE absente de la table MEDICAL";
}

// Toutes les 4 s : la dernière température remplace l'ancienne dans MEDICAL.TEMPERATURE
void ColdChain::enregistrer()
{
    if (!m_derniere.isValid() || m_derniere.secsTo(QDateTime::currentDateTime()) > 10)
        return;                                         // pas de mesure récente
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isValid() || !db.isOpen())
        return;
    if (!m_oracle) {
        verifierOracle();                               // colonne ajoutée entre-temps ?
        if (!m_oracle)
            return;
    }

    QSqlQuery q(db);
    // dossier visé : celui sélectionné dans l'application, sinon le dernier dossier
    qlonglong id = 0;
    const QVariant sel = MedicalRecord::versNombre(m_dossier);   // "MED-012" -> 12
    if (!sel.isNull()) {
        id = sel.toLongLong();
    } else if (q.exec("SELECT NVL(MAX(ID_DOSSIER), 0) FROM MEDICAL") && q.next()) {
        id = q.value(0).toLongLong();
    }
    if (id <= 0)
        return;

    const QString sql = QString("UPDATE MEDICAL SET TEMPERATURE = %1 WHERE ID_DOSSIER = %2")
                            .arg(QString::number(m_temperature, 'f', 1)).arg(id);
    if (q.exec(sql)) {
        ++m_nbEnregistres;
        m_dernierDossier = id;
        m_erreurOracle.clear();
        qDebug() << "[Arduino] TEMPERATURE =" << m_temperature << "-> ID_DOSSIER" << id;
    } else {
        m_erreurOracle = q.lastError().text();
        qDebug() << "[Arduino] Oracle :" << m_erreurOracle;
    }
    emit changed();
}
