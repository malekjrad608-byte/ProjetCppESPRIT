#include "statsdialog.h"
#include "hoverglow.h"
#include "icons.h"
#include "theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QFontMetrics>
#include <QMap>
#include <QPair>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <algorithm>

// =====================================================================
//  Statistiques = AIDE A LA DECISION pour le responsable de la clinique
//  (le suivi du nettoyage est dans le rapport PDF, pas ici)
//
//   - 4 tuiles : taux d'occupation, places libres, places bloquees, types satures
//   - donut : repartition des locaux par etat
//   - barres : occupation par service (lien LOCAL -> SERVICE) et par etage
//   - recommandations calculees automatiquement
// =====================================================================

namespace {

// ------------------------------------------------------------------ couleurs
const QColor cAvail(0x4a, 0xa5, 0x7a);
const QColor cBusy(0x5b, 0x76, 0xc9);
const QColor cDirty(0xd0, 0x5a, 0x55);
const QColor cOos(0xa9, 0xb4, 0xb8);

// vert (<50), orange (50-79), rouge (>=80)
QColor rateColor(int pct)
{
    if (pct >= 80) return Theme::Red;
    if (pct >= 50) return QColor(0xe0, 0x9b, 0x3d);
    return cAvail;
}

// ------------------------------------------------------------------ donnees
struct Group {             // un groupe de locaux (un type, un service ou un etage)
    QString name;
    int rooms = 0;         // nombre de locaux
    int places = 0;        // places des locaux en service
    int occ = 0;           // animaux presents
    int freeNow = 0;       // places utilisables tout de suite (Disponible / Occupé)
    int dirty = 0;         // locaux a nettoyer
    int oos = 0;           // locaux hors service
    QStringList dirtyNames;
    int pct() const { return places > 0 ? qRound(100.0 * occ / places) : 0; }
};

void addTo(Group &g, const Local &l)
{
    g.rooms++;
    if (l.getOutOfService()) {
        g.oos++;
        return;
    }
    g.places += l.getCapacity();
    g.occ += l.getOccupancy();
    if (l.getEtat() == Local::ANettoyer) {
        g.dirty++;
        g.dirtyNames << l.getName();
    } else {
        g.freeNow += l.getCapacity() - l.getOccupancy();
    }
}

// ------------------------------------------------------------------ donut (repartition par etat)
class Donut : public QWidget
{
public:
    Donut(const QList<QPair<int, QColor>> &parts, int total, QWidget *parent = nullptr)
        : QWidget(parent), m_parts(parts), m_total(total)
    {
        setFixedSize(170, 170);
    }
    void setProgress(qreal v) { m_p = v; update(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r(14, 14, width() - 28, height() - 28);
        p.setPen(QPen(QColor(0xee, 0xf3, 0xf5), 22, Qt::SolidLine, Qt::FlatCap));
        p.drawArc(r, 0, 360 * 16);
        if (m_total > 0) {
            // les segments se dessinent l'un apres l'autre (animation d'ouverture)
            qreal start = 90.0, left = 360.0 * m_p;
            for (const auto &part : m_parts) {
                if (part.first <= 0 || left <= 0)
                    continue;
                const qreal span = qMin(left, 360.0 * part.first / m_total);
                p.setPen(QPen(part.second, 22, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(r, int(start * 16), -int(span * 16));
                start -= span;
                left -= span;
            }
        }
        p.setPen(Theme::Ink);
        p.setFont(Theme::font(20, true));
        p.drawText(QRectF(0, height() / 2.0 - 22, width(), 30), Qt::AlignCenter,
                   QString::number(qRound(m_total * m_p)));
        p.setPen(Theme::Muted);
        p.setFont(Theme::font(8.5));
        p.drawText(QRectF(0, height() / 2.0 + 6, width(), 16), Qt::AlignCenter, QStringLiteral("locaux"));
    }

private:
    QList<QPair<int, QColor>> m_parts;
    int m_total;
    qreal m_p = 1.0;
};

// ------------------------------------------------------------------ une barre horizontale
//  libelle .......... [=========       ]  3/4 · 75 %
class HBar : public QWidget
{
public:
    HBar(const Group &g, QWidget *parent = nullptr) : QWidget(parent), m_g(g)
    {
        setFixedHeight(30);
        setToolTip(QStringLiteral("%1 : %2 animal(aux) pour %3 place(s), %4 place(s) libre(s)")
                       .arg(g.name).arg(g.occ).arg(g.places).arg(g.freeNow));
    }
    void setProgress(qreal v) { m_p = v; update(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const int labelW = 120, valueW = 92;
        p.setPen(Theme::Ink);
        p.setFont(Theme::font(9.5, true));
        const QString name = QFontMetrics(p.font()).elidedText(m_g.name, Qt::ElideRight, labelW - 6);
        p.drawText(QRectF(0, 0, labelW, height()), Qt::AlignVCenter | Qt::AlignLeft, name);

        const QRectF track(labelW, height() / 2.0 - 7, width() - labelW - valueW, 14);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0xee, 0xf3, 0xf5));
        p.drawRoundedRect(track, 7, 7);
        const int pct = m_g.pct();
        const QColor c = rateColor(pct);
        const qreal w = track.width() * qMin(100, pct) / 100.0 * m_p;
        if (w >= 1.0) {
            p.setBrush(c);
            p.drawRoundedRect(QRectF(track.left(), track.top(), w, track.height()), 7, 7);
        }
        p.setPen(c);
        p.setFont(Theme::font(9.5, true));
        p.drawText(QRectF(width() - valueW + 6, 0, valueW - 6, height()), Qt::AlignVCenter | Qt::AlignRight,
                   QStringLiteral("%1/%2 · %3 %").arg(m_g.occ).arg(m_g.places).arg(qRound(pct * m_p)));
    }

private:
    Group m_g;
    qreal m_p = 1.0;
};

// ------------------------------------------------------------------ petits outils de mise en page
QWidget *sectionTitle(const QString &icon, const QString &text, const QString &hint)
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(2);
    auto *row = new QHBoxLayout;
    row->setSpacing(8);
    auto *ic = new QLabel;
    ic->setPixmap(Icons::pixmap(icon, Theme::Teal, 18));
    auto *t = new QLabel(text);
    t->setObjectName("panelTitle");
    row->addWidget(ic);
    row->addWidget(t);
    row->addStretch();
    v->addLayout(row);
    auto *s = new QLabel(hint);
    s->setObjectName("sub");
    s->setWordWrap(true);
    v->addWidget(s);
    return w;
}

QFrame *card()
{
    auto *f = new QFrame;
    f->setObjectName("panel");
    return f;
}

struct Counter {
    QLabel *label;
    int target;
    QString suffix;
};

// une recommandation : niveau 2 = urgent (rouge), 1 = attention (orange), 0 = info (vert)
struct Advice {
    int level;
    QString text;
};

} // namespace

// =====================================================================

StatsDialog::StatsDialog(const QList<Local> &all, QWidget *parent) : QDialog(parent)
{
    setObjectName("statsDialog");
    setWindowTitle(QStringLiteral("Statistiques des locaux"));
    resize(1000, 780);
    setMinimumSize(860, 600);

    // ------------------------------------------------------------ calculs
    // nom du service (CATEGORIE) lu dans la table des services
    QMap<int, QString> serviceName;
    for (const auto &sv : Local::services())
        serviceName[sv.first] = sv.second.section(QStringLiteral(" - "), 0, 0).trimmed();

    Group global;
    QMap<QString, Group> byType, byService;
    QMap<int, Group> byFloor;
    int nAvail = 0, nBusy = 0, nDirty = 0, nOos = 0, blocked = 0;

    QStringList alertesTemp;   // salles de stock hors de leur intervalle de temperature
    for (const Local &l : all) {
        // une salle de stock ne recoit pas d'animaux : elle compte dans la repartition par etat,
        // mais pas dans les places, l'occupation ni la saturation
        if (l.estStock()) {
            switch (l.state()) {
            case RoomState::Available:    ++nAvail; break;
            case RoomState::Occupied:     ++nBusy; break;
            case RoomState::ToClean:      ++nDirty; break;
            case RoomState::OutOfService: ++nOos; break;
            }
            if (l.alerteTemperature())
                alertesTemp << QStringLiteral("<b>%1</b> (%2)").arg(l.getName(), l.texteTemperature());
            continue;
        }
        switch (l.state()) {
        case RoomState::Available:    ++nAvail; break;
        case RoomState::Occupied:     ++nBusy; break;
        case RoomState::ToClean:      ++nDirty; blocked += l.getCapacity(); break;
        case RoomState::OutOfService: ++nOos;   blocked += l.getCapacity(); break;
        }
        addTo(global, l);

        Group &t = byType[l.getType()];
        t.name = l.getType();
        addTo(t, l);

        const QString sName = serviceName.value(l.getIdService(),
                                                QStringLiteral("Service %1").arg(l.getIdService()));
        Group &s = byService[sName];
        s.name = sName;
        addTo(s, l);

        Group &f = byFloor[l.getFloor()];
        f.name = l.floorText();
        addTo(f, l);
    }
    const int total = all.size();

    // types satures : il existe des locaux de ce type mais plus aucune place utilisable
    QStringList saturated;
    for (const Group &t : byType)
        if (t.rooms > 0 && t.freeNow == 0)
            saturated << t.name;

    // ------------------------------------------------------------ recommandations
    QList<Advice> advices;
    for (const Group &t : byType) {
        if (t.rooms > 0 && t.oos == t.rooms) {
            advices << Advice{ 2, QStringLiteral("<b>%1</b> : tous les locaux sont hors service, ce service est bloqué. "
                                                 "Remise en service prioritaire.").arg(t.name) };
            continue;
        }
        if (t.freeNow == 0) {
            QString txt = QStringLiteral("<b>%1</b> saturé : aucune place libre, même pour une urgence.").arg(t.name);
            if (!t.dirtyNames.isEmpty())
                txt += QStringLiteral(" Nettoyer <b>%1</b> libérerait une place rapidement.")
                           .arg(t.dirtyNames.join(QStringLiteral(", ")));
            else if (t.rooms == 1)
                txt += QStringLiteral(" Un seul local de ce type : prévoir un 2<sup>e</sup> local.");
            advices << Advice{ 2, txt };
        } else if (t.pct() >= 80) {
            advices << Advice{ 1, QStringLiteral("<b>%1</b> presque plein (%2 %) : plus que %3 place(s).")
                                      .arg(t.name).arg(t.pct()).arg(t.freeNow) };
        } else if (t.places >= 4 && t.pct() <= 20 && t.rooms >= 1) {
            advices << Advice{ 0, QStringLiteral("<b>%1</b> peu utilisé (%2 %) : capacité disponible pour accueillir plus d'animaux.")
                                      .arg(t.name).arg(t.pct()) };
        }
    }
    if (!alertesTemp.isEmpty())
        advices << Advice{ 2, QStringLiteral("Température hors intervalle dans : %1. "
                                             "Vérifier le réfrigérateur et déplacer les produits sensibles.")
                                  .arg(alertesTemp.join(QStringLiteral(", "))) };
    if (blocked > 0)
        advices << Advice{ 1, QStringLiteral("<b>%1 place(s)</b> bloquée(s) par des locaux à nettoyer ou hors service.")
                                  .arg(blocked) };
    if (global.pct() >= 85)
        advices << Advice{ 2, QStringLiteral("La clinique est presque pleine (%1 %) : limiter les admissions non urgentes.")
                                  .arg(global.pct()) };
    std::stable_sort(advices.begin(), advices.end(),
                     [](const Advice &a, const Advice &b) { return a.level > b.level; });
    if (advices.isEmpty())
        advices << Advice{ 0, QStringLiteral("Aucune alerte : la capacité de la clinique est suffisante.") };

    QList<Counter> counters;
    QList<HBar *> bars;

    // ------------------------------------------------------------ mise en page
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *page = new QWidget;
    page->setObjectName("statsDialog");
    auto *root = new QVBoxLayout(page);
    root->setContentsMargins(28, 24, 28, 22);
    root->setSpacing(16);
    scroll->setWidget(page);
    outer->addWidget(scroll);

    // titre
    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(12);
    auto *tIcon = new QLabel;
    tIcon->setPixmap(Icons::pixmap("chart", Theme::Teal, 34));
    auto *tCol = new QVBoxLayout;
    tCol->setSpacing(0);
    auto *title = new QLabel(QStringLiteral("Statistiques des locaux"));
    title->setObjectName("statsTitle");
    auto *sub = new QLabel(QStringLiteral("Aide à la décision : capacité, saturation et recommandations"));
    sub->setObjectName("sub");
    tCol->addWidget(title);
    tCol->addWidget(sub);
    titleRow->addWidget(tIcon);
    titleRow->addLayout(tCol);
    titleRow->addStretch();
    root->addLayout(titleRow);

    // ---- 4 tuiles
    auto makeTile = [&](const QString &name, int value, const QString &suffix, const QString &sub2,
                        const QString &icon, const QColor &bg, const QColor &fg) -> QWidget * {
        auto *f = new QFrame;
        f->setObjectName("statTile");
        f->setStyleSheet(QStringLiteral("#statTile{background:%1;border-radius:14px;}").arg(bg.name()));
        auto *h = new QHBoxLayout(f);
        h->setContentsMargins(16, 14, 16, 14);
        h->setSpacing(14);
        auto *ic = new QLabel;
        ic->setPixmap(Icons::pixmap(icon, fg, 30));
        auto *v = new QVBoxLayout;
        v->setSpacing(1);
        auto *t = new QLabel(name);
        t->setStyleSheet(QStringLiteral("color:%1;font-size:12px;").arg(fg.name()));
        auto *val = new QLabel(QStringLiteral("0") + suffix);
        val->setStyleSheet(QStringLiteral("color:%1;font-size:26px;font-weight:700;").arg(fg.darker(120).name()));
        auto *s = new QLabel(sub2);
        s->setStyleSheet(QStringLiteral("color:#4a6770;font-size:11px;"));
        s->setWordWrap(true);
        v->addWidget(t);
        v->addWidget(val);
        v->addWidget(s);
        h->addWidget(ic);
        h->addLayout(v, 1);
        counters.append(Counter{ val, value, suffix });
        return f;
    };

    auto *tiles = new QHBoxLayout;
    tiles->setSpacing(14);
    tiles->addWidget(makeTile(QStringLiteral("Taux d'occupation"), global.pct(), QStringLiteral(" %"),
        QStringLiteral("%1 %2 pour %3 places").arg(global.occ)
            .arg(global.occ > 1 ? QStringLiteral("animaux") : QStringLiteral("animal")).arg(global.places), "chart",
        Theme::OrangeLight, Theme::OrangeText));
    tiles->addWidget(makeTile(QStringLiteral("Places libres"), global.freeNow, QString(),
        QStringLiteral("utilisables tout de suite"), "check",
        Theme::GreenLight, Theme::Green));
    tiles->addWidget(makeTile(QStringLiteral("Places bloquées"), blocked, QString(),
        QStringLiteral("locaux à nettoyer ou hors service"), "alert",
        QColor(0xee, 0xf2, 0xf3), QColor(0x5f, 0x72, 0x78)));
    tiles->addWidget(makeTile(QStringLiteral("Types saturés"), saturated.size(), QString(),
        saturated.isEmpty() ? QStringLiteral("aucun type plein") : saturated.join(QStringLiteral(", ")),
        "bell", Theme::RedLight, Theme::Red));
    root->addLayout(tiles);

    // ---- ligne : donut (etat) | barres par service
    auto *mid = new QHBoxLayout;
    mid->setSpacing(16);

    auto *donutCard = card();
    auto *dv = new QVBoxLayout(donutCard);
    dv->setContentsMargins(18, 16, 18, 16);
    dv->setSpacing(10);
    dv->addWidget(sectionTitle("rooms", QStringLiteral("Répartition par état"),
                               QStringLiteral("Combien de locaux dans chaque état")));
    auto *donut = new Donut({ { nAvail, cAvail }, { nBusy, cBusy }, { nDirty, cDirty }, { nOos, cOos } }, total);
    auto *drow = new QHBoxLayout;
    drow->addWidget(donut);
    auto *dleg = new QLabel(QStringLiteral(
        "<table cellspacing='4'>"
        "<tr><td><span style='color:%1;font-size:15px'>●</span></td><td>Disponible</td><td><b>%2</b></td></tr>"
        "<tr><td><span style='color:%3;font-size:15px'>●</span></td><td>Occupé</td><td><b>%4</b></td></tr>"
        "<tr><td><span style='color:%5;font-size:15px'>●</span></td><td>À nettoyer</td><td><b>%6</b></td></tr>"
        "<tr><td><span style='color:%7;font-size:15px'>●</span></td><td>Hors service</td><td><b>%8</b></td></tr>"
        "</table>")
        .arg(cAvail.name()).arg(nAvail).arg(cBusy.name()).arg(nBusy)
        .arg(cDirty.name()).arg(nDirty).arg(cOos.name()).arg(nOos));
    dleg->setTextFormat(Qt::RichText);
    drow->addSpacing(8);
    drow->addWidget(dleg, 1, Qt::AlignVCenter);
    dv->addLayout(drow);
    dv->addStretch();
    mid->addWidget(donutCard, 4);

    auto barCard = [&](const QString &icon, const QString &titleText, const QString &hint,
                       const QList<Group> &groups) -> QFrame * {
        auto *c = card();
        auto *v = new QVBoxLayout(c);
        v->setContentsMargins(18, 16, 18, 16);
        v->setSpacing(6);
        v->addWidget(sectionTitle(icon, titleText, hint));
        v->addSpacing(4);
        if (groups.isEmpty()) {
            auto *none = new QLabel(QStringLiteral("Aucun local."));
            none->setObjectName("sub");
            v->addWidget(none);
        }
        for (const Group &g : groups) {
            auto *b = new HBar(g);
            bars.append(b);
            v->addWidget(b);
        }
        v->addStretch();
        return c;
    };

    QList<Group> services = byService.values();
    std::stable_sort(services.begin(), services.end(),
                     [](const Group &a, const Group &b) { return a.pct() > b.pct(); });
    mid->addWidget(barCard("services", QStringLiteral("Occupation par service"),
                           QStringLiteral("Quel service remplit le plus ses locaux"), services), 5);
    root->addLayout(mid);

    // ---- ligne : barres par etage | recommandations
    auto *low = new QHBoxLayout;
    low->setSpacing(16);
    low->addWidget(barCard("map", QStringLiteral("Occupation par étage"),
                           QStringLiteral("Où se trouvent les animaux dans le bâtiment"), byFloor.values()), 4);

    auto *recoCard = card();
    auto *rv = new QVBoxLayout(recoCard);
    rv->setContentsMargins(18, 16, 18, 16);
    rv->setSpacing(8);
    rv->addWidget(sectionTitle("brain", QStringLiteral("Recommandations"),
                               QStringLiteral("Calculées automatiquement à partir de l'état des locaux")));
    for (const Advice &a : advices) {
        const QColor bg = a.level == 2 ? Theme::RedLight : a.level == 1 ? Theme::OrangeLight : Theme::GreenLight;
        const QColor fg = a.level == 2 ? Theme::Red : a.level == 1 ? Theme::OrangeText : Theme::Green;
        auto *line = new QLabel(a.text);
        line->setTextFormat(Qt::RichText);
        line->setWordWrap(true);
        line->setStyleSheet(QStringLiteral(
            "background:%1;border-left:4px solid %2;border-radius:8px;padding:8px 12px;color:#1d3b44;")
            .arg(bg.name(), fg.name()));
        rv->addWidget(line);
    }
    rv->addStretch();
    low->addWidget(recoCard, 5);
    root->addLayout(low);

    // ---- bouton fermer
    auto *btnRow = new QHBoxLayout;
    btnRow->addStretch();
    auto *close = new QPushButton(QStringLiteral("Fermer"));
    close->setProperty("role", "primary");
    close->setCursor(Qt::PointingHandCursor);
    close->setMinimumWidth(150);
    HoverGlow::attach(close);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    btnRow->addWidget(close);
    root->addLayout(btnRow);

    // ------------------------------------------------------------ animation d'ouverture
    auto apply = [counters, bars, donut](qreal v) {
        for (const Counter &c : counters)
            c.label->setText(QString::number(qRound(c.target * v)) + c.suffix);
        for (HBar *b : bars)
            b->setProgress(v);
        donut->setProgress(v);
    };
    if (Theme::animations) {
        apply(0.0);
        auto *a = new QVariantAnimation(this);
        a->setDuration(900);
        a->setStartValue(0.0);
        a->setEndValue(1.0);
        a->setEasingCurve(QEasingCurve::OutCubic);
        connect(a, &QVariantAnimation::valueChanged, this,
                [apply](const QVariant &v) { apply(v.toReal()); });
        a->start(QAbstractAnimation::DeleteWhenStopped);
    } else {
        apply(1.0);
    }
}
