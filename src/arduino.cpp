#include "arduino.h"
#include "icons.h"
#include "local.h"
#include "localrepository.h"
#include "theme.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>

// =====================================================================
//  1. Classe Arduino : port serie + lecture de la base
// =====================================================================

Arduino::Arduino()
{
    serial = new QSerialPort;
}

Arduino::~Arduino()
{
    close_arduino();
    delete serial;
}

// Recherche la carte Arduino puis ouvre le port serie
int Arduino::connect_arduino(const QString &portName)
{
    arduino_is_available = false;
    arduino_port_name.clear();

    if (!portName.isEmpty()) {                 // port choisi dans l'interface
        arduino_port_name = portName;
        arduino_is_available = true;
    } else {                                   // recherche automatique (comme l'atelier)
        for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
            if (info.hasVendorIdentifier() && info.hasProductIdentifier()) {
                const quint16 v = info.vendorIdentifier();
                const quint16 p = info.productIdentifier();
                if ((v == arduino_uno_vendor_id && p == arduino_uno_product_id) || v == ch340_vendor_id) {
                    arduino_port_name = info.portName();
                    arduino_is_available = true;
                    break;
                }
            }
        }
    }
    if (!arduino_is_available)
        return -1;                             // carte introuvable

    serial->setPortName(arduino_port_name);
    if (!serial->open(QSerialPort::ReadWrite))
        return 1;                              // port occupe (ex. moniteur serie ouvert)

    serial->setBaudRate(QSerialPort::Baud9600);       // meme vitesse que Serial.begin(9600)
    serial->setDataBits(QSerialPort::Data8);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);
    return 0;
}

int Arduino::close_arduino()
{
    if (serial->isOpen()) {
        serial->close();
        return 0;
    }
    return 1;
}

// OUTPUT (Emna) : Qt -> Arduino
int Arduino::write_to_arduino(const QByteArray &d)
{
    if (!serial->isWritable())
        return 1;
    return serial->write(d) == d.size() ? 0 : 1;
}

// INPUT (Rawand) : Arduino -> Qt  (pas utilise par la partie OUTPUT)
QByteArray Arduino::read_from_arduino()
{
    if (serial->isReadable())
        data = serial->readAll();
    else
        data.clear();
    return data;
}

static QString s_erreur;   // dernier message d'erreur de la lecture en base

// Message d'erreur lisible : seulement la premiere ligne du message Oracle
// (le pilote ODBC ajoute parfois des caracteres illisibles apres)
static QString texteErreur(const QSqlError &e)
{
    QString t = e.databaseText().trimmed();
    if (t.isEmpty())
        t = e.text().trimmed();
    return t.section('\n', 0, 0).trimmed();
}

QString Arduino::derniereErreur()
{
    return s_erreur;
}

// Lit LA salle de stock directement dans Oracle (requete preparee).
// Appelee toutes les 5 s par la fenetre "Ecran LCD" : la valeur envoyee a l'Arduino
// vient TOUJOURS de la base.
bool Arduino::lireTemperatureStock(int &id, QString &nom, double &temperature)
{
    QSqlQuery query;
    query.prepare("SELECT ID_LOCAL, NOM_LOCAL, TEMPERATURE FROM LOCAL WHERE TYPE = :type");
    query.bindValue(":type", QStringLiteral("Stock"));

    if (!query.exec()) {                       // erreur SQL
        s_erreur = texteErreur(query.lastError());
        return false;
    }
    if (!query.next()) {                       // aucune salle de stock
        s_erreur = QStringLiteral("Aucune salle de stock dans la base.");
        return false;
    }
    id  = query.value(0).toInt();
    nom = query.value(1).toString();
    if (query.value(2).isNull()) {             // salle pas encore mesuree
        s_erreur = QStringLiteral("Pas encore de température enregistrée dans la base.");
        return false;
    }
    // Oracle configure en francais peut renvoyer "1,5" : C++ attend "1.5"
    QString texte = query.value(2).toString();
    texte.replace(QLatin1Char(','), QLatin1Char('.'));
    bool ok = false;
    temperature = texte.toDouble(&ok);
    s_erreur = ok ? QString() : QStringLiteral("Température illisible dans la base.");
    return ok;
}

// =====================================================================
//  2. Fenetre "Écran LCD"
// =====================================================================

// Toutes les 5 secondes : lecture de la base -> comparaison -> envoi a l'Arduino
static const int PERIODE_MS = 5000;

// =====================================================================
//  Miroir de l'ecran LCD 16x2 : montre exactement ce que l'Arduino affiche
// =====================================================================
class LcdPreview : public QWidget
{
public:
    explicit LcdPreview(QWidget *parent = nullptr) : QWidget(parent) { setFixedSize(360, 112); }

    void setLines(const QString &l1, const QString &l2, bool alerte)
    {
        m_l1 = l1;
        m_l2 = l2;
        m_alerte = alerte;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath frame;
        frame.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 10, 10);
        p.fillPath(frame, m_alerte ? QColor(0xa2, 0x3f, 0x3c) : QColor(0x1d, 0x3b, 0x44));

        const QRectF glass = QRectF(rect()).adjusted(16, 16, -16, -16);
        QPainterPath g;
        g.addRoundedRect(glass, 4, 4);
        p.fillPath(g, QColor(0x9f, 0xc9, 0x3c));

        QFont f(QStringLiteral("Consolas"));
        f.setStyleHint(QFont::Monospace);
        f.setPixelSize(24);
        f.setBold(true);
        p.setFont(f);
        p.setPen(QColor(0x1b, 0x2a, 0x10));
        const qreal h = glass.height() / 2;
        p.drawText(QRectF(glass.left() + 10, glass.top(), glass.width() - 20, h),
                   Qt::AlignLeft | Qt::AlignVCenter, m_l1.leftJustified(16, ' ', true));
        p.drawText(QRectF(glass.left() + 10, glass.top() + h, glass.width() - 20, h),
                   Qt::AlignLeft | Qt::AlignVCenter, m_l2.leftJustified(16, ' ', true));
    }

private:
    QString m_l1 = QStringLiteral("ANIWORLD Stock");
    QString m_l2 = QStringLiteral("Non connecte");
    bool m_alerte = false;
};

// =====================================================================
//  Petite LED dessinee : copie de la LED verte / rouge de la maquette
// =====================================================================
class LedWidget : public QWidget
{
public:
    LedWidget(const QColor &couleur, const QString &texte, QWidget *parent = nullptr)
        : QWidget(parent), m_couleur(couleur), m_texte(texte) { setFixedSize(70, 64); }

    void setAllumee(bool on)
    {
        if (on == m_on) return;
        m_on = on;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF c(width() / 2.0, 20);
        if (m_on) {                                   // halo quand la LED est allumee
            QColor halo = m_couleur;
            halo.setAlpha(70);
            p.setPen(Qt::NoPen);
            p.setBrush(halo);
            p.drawEllipse(c, 18, 18);
        }
        p.setPen(QPen(QColor(0x1d, 0x3b, 0x44, 90), 1.5));
        p.setBrush(m_on ? m_couleur : QColor(0xd5, 0xdd, 0xe0));
        p.drawEllipse(c, 12, 12);
        p.setPen(m_on ? QColor(0x1d, 0x3b, 0x44) : QColor(0x6f, 0x8a, 0x92));
        QFont f = font();
        f.setPixelSize(12);
        f.setBold(m_on);
        p.setFont(f);
        p.drawText(QRectF(0, 40, width(), 20), Qt::AlignCenter, m_texte);
    }

private:
    QColor m_couleur;
    QString m_texte;
    bool m_on = false;
};

namespace {

// L'ecran LCD ne connait pas les accents ; ';' est reserve au protocole
QString sansAccents(const QString &s)
{
    const QString d = s.normalized(QString::NormalizationForm_D);
    QString out;
    for (const QChar c : d)
        if (c.unicode() >= 32 && c.unicode() < 127 && c != QLatin1Char(';'))
            out.append(c);
    return out.trimmed();
}

QPushButton *bouton(const QString &text, const char *role)
{
    auto *b = new QPushButton(text);
    b->setProperty("role", role);
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(36);
    return b;
}

// Un bloc numerote : "1  ARDUINO", "2  SALLE DE STOCK (BASE)", ...
QVBoxLayout *bloc(QVBoxLayout *root, const QString &titre)
{
    auto *box = new QFrame;
    box->setObjectName("switchCard");
    auto *v = new QVBoxLayout(box);
    v->setContentsMargins(14, 10, 14, 12);
    v->setSpacing(6);
    auto *t = new QLabel(titre);
    t->setStyleSheet(QStringLiteral("font-weight:700;color:#1f5560;letter-spacing:1px;font-size:11px;"));
    v->addWidget(t);
    root->addWidget(box);
    return v;
}

QLabel *ligne(const QString &text = QString())
{
    auto *l = new QLabel(text);
    l->setStyleSheet(QStringLiteral("color:#1d3b44;"));
    l->setWordWrap(true);
    return l;
}

} // namespace

// =====================================================================

LcdDialog::LcdDialog(LocalRepository *repo, QWidget *parent)
    : QDialog(parent), m_repo(repo), m_timer(new QTimer(this))
{
    setWindowTitle(QStringLiteral("Écran LCD - salle de stock"));
    setMinimumWidth(500);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 18);
    root->setSpacing(10);

    // ---- titre
    auto *titleRow = new QHBoxLayout;
    auto *ic = new QLabel;
    ic->setPixmap(Icons::pixmap("thermo", Theme::Teal, 26));
    auto *title = new QLabel(QStringLiteral("Écran LCD – Salle de stock"));
    title->setStyleSheet(QStringLiteral("font-size:22px;font-weight:700;color:#1f5560;"));
    titleRow->addWidget(ic);
    titleRow->addWidget(title);
    titleRow->addStretch();
    root->addLayout(titleRow);
    auto *sub = new QLabel(QStringLiteral("Toutes les 5 secondes, la température enregistrée dans la base "
                                          "est lue, comparée à l'intervalle 2 à 8 °C, puis envoyée "
                                          "à l'Arduino (écran LCD + LED)."));
    sub->setObjectName("sub");
    sub->setWordWrap(true);
    root->addWidget(sub);

    // ---- (1) Arduino
    QVBoxLayout *b1 = bloc(root, QStringLiteral("①  ARDUINO"));
    auto *portRow = new QHBoxLayout;
    m_port = new QComboBox;
    m_refresh = bouton(QStringLiteral("Actualiser"), "ghost");
    m_refresh->setIcon(QIcon(Icons::pixmap("refresh", Theme::Teal, 16)));
    portRow->addWidget(m_port, 1);
    portRow->addWidget(m_refresh);
    b1->addLayout(portRow);
    auto *connRow = new QHBoxLayout;
    m_etatConnexion = ligne(QStringLiteral("●  Non connecté"));
    m_connect = bouton(QStringLiteral("Connecter"), "primary");
    connRow->addWidget(m_etatConnexion, 1);
    connRow->addWidget(m_connect);
    b1->addLayout(connRow);

    // ---- (2) Salle de stock : valeurs lues dans la base
    QVBoxLayout *b2 = bloc(root, QStringLiteral("②  SALLE DE STOCK (BASE ORACLE)"));
    m_nomSalle = ligne();
    m_nomSalle->setStyleSheet(QStringLiteral("font-weight:700;color:#1d3b44;font-size:14px;"));
    m_tempBase = ligne();
    m_verdict = ligne();
    m_derniereLecture = ligne(QStringLiteral("Dernière lecture : —"));
    m_derniereLecture->setObjectName("sub");
    b2->addWidget(m_nomSalle);
    b2->addWidget(m_tempBase);
    b2->addWidget(m_verdict);
    b2->addWidget(m_derniereLecture);

    // ---- (3) Miroir de l'afficheur
    QVBoxLayout *b3 = bloc(root, QStringLiteral("③  MIROIR DE L'AFFICHEUR"));
    auto *mirRow = new QHBoxLayout;
    m_preview = new LcdPreview;
    m_ledVerte = new LedWidget(QColor(0x2e, 0xc2, 0x6a), QStringLiteral("OK"));
    m_ledRouge = new LedWidget(QColor(0xe0, 0x3c, 0x36), QStringLiteral("Alerte"));
    mirRow->addWidget(m_preview);
    mirRow->addStretch();
    mirRow->addWidget(m_ledVerte);
    mirRow->addWidget(m_ledRouge);
    b3->addLayout(mirRow);
    m_message = ligne(QStringLiteral("Dernier message envoyé : —"));
    m_message->setObjectName("sub");
    m_message->setTextInteractionFlags(Qt::TextSelectableByMouse);
    b3->addWidget(m_message);

    m_status = new QLabel;
    m_status->setWordWrap(true);
    root->addWidget(m_status);

    auto *btnRow = new QHBoxLayout;
    auto *close = bouton(QStringLiteral("Fermer"), "ghost");
    btnRow->addStretch();
    btnRow->addWidget(close);
    root->addLayout(btnRow);

    // ---- signaux
    connect(m_refresh, &QPushButton::clicked, this, [this] { remplirPorts(); });
    connect(m_connect, &QPushButton::clicked, this, [this] {
        if (A.estConnecte()) deconnecter();
        else                    connecter();
    });
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    m_timer->setInterval(PERIODE_MS);
    connect(m_timer, &QTimer::timeout, this, [this] { cycle(); });

    remplirPorts();
    cycle();   // premiere lecture de la base (rien n'est envoye tant que l'Arduino n'est pas connecte)
    setStatus(QStringLiteral("Choisissez le port de l'Arduino puis « Connecter ». "
                             "Fermez d'abord le moniteur série d'Arduino IDE."), Theme::Muted);
}

LcdDialog::~LcdDialog()
{
    m_timer->stop();
    A.close_arduino();
}

// Ports serie : les ports USB (Arduino Uno, CH340...) en premier et choisis par defaut.
// Les ports Bluetooth (COM3 "Lien série sur Bluetooth") ne sont pas des Arduino.
void LcdDialog::remplirPorts()
{
    const QString avant = m_port->currentData().toString();
    m_port->clear();
    QList<QSerialPortInfo> usb, autres;
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts())
        (info.hasVendorIdentifier() ? usb : autres).append(info);

    for (const QSerialPortInfo &info : usb)
        m_port->addItem(QStringLiteral("%1  -  %2  (USB)").arg(info.portName(), info.description()),
                        info.portName());
    for (const QSerialPortInfo &info : autres)
        m_port->addItem(QStringLiteral("%1  -  %2").arg(info.portName(), info.description()),
                        info.portName());

    if (m_port->count() == 0) {
        m_port->addItem(QStringLiteral("Aucun port : branchez l'Arduino puis « Actualiser »"), QString());
        return;
    }
    const int idx = m_port->findData(avant);
    m_port->setCurrentIndex(idx >= 0 ? idx : 0);   // sinon : le premier port USB
}

void LcdDialog::connecter()
{
    const QString nom = m_port->currentData().toString();
    if (nom.isEmpty()) {
        setStatus(QStringLiteral("Aucun port choisi."), Theme::Red);
        return;
    }
    // connexion par la classe Arduino (port choisi, 9600 bauds)
    const int ret = A.connect_arduino(nom);
    if (ret == -1) {
        setStatus(QStringLiteral("Arduino introuvable : branchez la carte puis « Actualiser »."), Theme::Red);
        return;
    }
    if (ret == 1) {
        setStatus(QStringLiteral("Impossible d'ouvrir %1. Fermez le moniteur série d'Arduino IDE "
                                 "(un seul programme peut utiliser le port).").arg(nom), Theme::Red);
        return;
    }
    m_connect->setText(QStringLiteral("Déconnecter"));
    m_port->setEnabled(false);
    m_refresh->setEnabled(false);
    m_etatConnexion->setText(QStringLiteral("●  Connecté à %1 – mise à jour toutes les 5 s").arg(nom));
    m_etatConnexion->setStyleSheet(QStringLiteral("color:#2e8b57;font-weight:600;"));
    setStatus(QStringLiteral("Connecté. L'Arduino redémarre à l'ouverture du port : premier envoi dans 2 s."),
              Theme::Muted);

    // l'Arduino redemarre quand on ouvre le port : on attend 2 s avant le premier envoi
    QTimer::singleShot(2000, this, [this] {
        if (A.estConnecte()) {
            cycle();
            m_timer->start();
        }
    });
}

void LcdDialog::deconnecter()
{
    m_timer->stop();
    A.close_arduino();
    m_connect->setText(QStringLiteral("Connecter"));
    m_port->setEnabled(true);
    m_refresh->setEnabled(true);
    m_etatConnexion->setText(QStringLiteral("●  Non connecté"));
    m_etatConnexion->setStyleSheet(QStringLiteral("color:#6f8a92;"));
    m_ledVerte->setAllumee(false);
    m_ledRouge->setAllumee(false);
    setStatus(QStringLiteral("Déconnecté."), Theme::Muted);
}

// =====================================================================
//  OUTPUT (Emna) : base -> Qt -> Arduino     (appele toutes les 5 s)
// =====================================================================
void LcdDialog::cycle()
{
    int id = 0;
    QString nom;
    double t = 0;

    // 1. lecture dans la base Oracle
    const bool mesure = Arduino::lireTemperatureStock(id, nom, t);
    m_derniereLecture->setText(QStringLiteral("Dernière lecture : %1")
                                   .arg(QTime::currentTime().toString("HH:mm:ss")));

    if (id == 0) {                                   // aucune salle de stock (ou erreur SQL)
        m_nomSalle->setText(QStringLiteral("Aucune salle de stock"));
        m_tempBase->setText(Arduino::derniereErreur());
        m_verdict->clear();
        m_preview->setLines(QStringLiteral("ANIWORLD Stock"), QStringLiteral("Pas de salle"), false);
        m_ledVerte->setAllumee(false);
        m_ledRouge->setAllumee(false);
        return;
    }

    const QString ligne1 = sansAccents(nom).left(16);
    m_nomSalle->setText(nom);
    QByteArray trame;

    if (!mesure) {                                   // la salle existe mais pas encore de mesure
        m_tempBase->setText(QStringLiteral("Température en base : —  (pas encore mesurée)"));
        m_verdict->setText(QStringLiteral("Intervalle : %1 à %2 °C")
                               .arg(Local::TempMin, 0, 'f', 0).arg(Local::TempMax, 0, 'f', 0));
        m_verdict->setStyleSheet(QStringLiteral("color:#6f8a92;"));
        m_preview->setLines(ligne1, QStringLiteral("Pas de mesure"), false);
        m_ledVerte->setAllumee(false);
        m_ledRouge->setAllumee(false);
        trame = "L:" + ligne1.toLatin1() + ";--;VIDE\n";
    } else {
        // 2. comparaison avec l'intervalle (regle metier dans la classe Local)
        const bool ok = Local::temperatureOk(t);
        m_tempBase->setText(QStringLiteral("Température en base : <b>%1 °C</b>").arg(t, 0, 'f', 1));
        m_verdict->setText(QStringLiteral("Intervalle : %1 à %2 °C   %3")
                               .arg(Local::TempMin, 0, 'f', 0).arg(Local::TempMax, 0, 'f', 0)
                               .arg(ok ? QStringLiteral("✓ DANS L'INTERVALLE")
                                       : QStringLiteral("⚠ HORS INTERVALLE")));
        m_verdict->setStyleSheet(ok ? QStringLiteral("color:#2e8b57;font-weight:700;")
                                    : QStringLiteral("color:#c0504d;font-weight:700;"));

        // 5. miroir : meme texte que sur le vrai LCD
        const QString ligne2 = QStringLiteral("%1 °C %2").arg(t, 0, 'f', 1)
                                   .arg(ok ? QStringLiteral("NORMAL") : QStringLiteral("ALERTE"));
        m_preview->setLines(ligne1, ligne2, !ok);
        m_ledVerte->setAllumee(ok);
        m_ledRouge->setAllumee(!ok);

        trame = "L:" + ligne1.toLatin1() + ";" + QByteArray::number(t, 'f', 1) + ";"
                + (ok ? "OK" : "ALERTE") + "\n";

        // la valeur a change dans la base (ex : SQL Developer) -> cartes, plan et alerte a jour
        const Local *l = m_repo->find(id);
        if (l && (!l->aTemperature() || std::fabs(l->getTemperature() - t) >= 0.05))
            m_repo->recharger();
    }

    // 3. envoi a l'Arduino (seulement si connecte)
    if (!A.estConnecte())
        return;
    if (A.write_to_arduino(trame) != 0) {
        setStatus(QStringLiteral("Envoi à l'Arduino impossible."), Theme::Red);
        return;
    }
    m_message->setText(QStringLiteral("Dernier message envoyé : ") + QString::fromLatin1(trame).trimmed());
    setStatus(QStringLiteral("✓ Valeur de la base envoyée à l'Arduino à %1.")
                  .arg(QTime::currentTime().toString("HH:mm:ss")),
              QColor(0x2f, 0x8a, 0x5f));
}

void LcdDialog::setStatus(const QString &text, const QColor &color)
{
    m_status->setText(text);
    m_status->setStyleSheet(QStringLiteral("color:%1;").arg(color.name()));
}
