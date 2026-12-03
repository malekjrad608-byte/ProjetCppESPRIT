#include "coldchain.h"
#include "../database/oracleconnection.h"

#include <QLocale>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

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
    if (connecte()) return;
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

    enregistrer(r, ancien != m_etat);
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

// ---------------------------------------------------------------- Oracle (facultatif)
void ColdChain::verifierOracle()
{
    m_oracle = false;
    m_erreurOracle.clear();
    QSqlDatabase db = OracleConnection::database();
    if (!OracleConnection::isOracle() || !db.isValid() || !db.isOpen()) {
        m_erreurOracle = "Base Oracle non connectée";
        return;
    }
    QSqlQuery q(db);
    if (!q.exec("SELECT COUNT(*) FROM USER_TABLES WHERE TABLE_NAME = 'FRIGO_TEMPERATURE'") || !q.next()) {
        m_erreurOracle = q.lastError().text();
        return;
    }
    m_oracle = q.value(0).toInt() > 0;
    if (!m_oracle)
        m_erreurOracle = "Table FRIGO_TEMPERATURE absente : mesures gardées en mémoire seulement";
}

void ColdChain::enregistrer(const FridgeReading &r, bool changement)
{
    if (!m_oracle)
        return;
    // une ligne à chaque changement d'état, sinon au plus toutes les 60 s (15 s en danger)
    const int pas = r.etat == "Danger" ? 15 : 60;
    if (!changement && m_dernierEnregistrement.isValid() && m_dernierEnregistrement.secsTo(r.date) < pas)
        return;
    QSqlDatabase db = OracleConnection::database();
    if (!db.isValid() || !db.isOpen())
        return;
    QSqlQuery q(db);
    q.prepare("INSERT INTO FRIGO_TEMPERATURE (ID_MESURE, DATE_MESURE, TEMPERATURE, ETAT, PORTE, SOURCE_MESURE) "
              "VALUES ((SELECT NVL(MAX(ID_MESURE), 0) + 1 FROM FRIGO_TEMPERATURE), :d, :t, :e, :p, :s)");
    q.bindValue(":d", r.date);
    q.bindValue(":t", r.temperature);
    q.bindValue(":e", r.etat);
    q.bindValue(":p", r.porteOuverte ? 1 : 0);
    q.bindValue(":s", r.source);
    if (q.exec()) {
        ++m_nbEnregistres;
        m_dernierEnregistrement = r.date;
        m_erreurOracle.clear();
    } else {
        m_erreurOracle = q.lastError().text();
    }
}
