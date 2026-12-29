#include "flatmap.h"
#include "theme.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QSet>
#include <QVariantAnimation>
#include <QtMath>
#include <algorithm>

FlatMap::FlatMap(bool compact, QWidget *parent) : QWidget(parent), m_compact(compact)
{
    setMouseTracking(true);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(480);
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_t = v.toReal();
        update();
    });

    // pulsation des locaux a nettoyer
    connect(&m_pulse, &QTimer::timeout, this, [this] {
        if (!Theme::animations || !isVisible())
            return;
        bool dirty = false;
        for (const Tile &t : m_tiles) {
            if (t.l.getEtat() == Local::ANettoyer || t.l.alerteTemperature()) {
                dirty = true;
                break;
            }
        }
        if (!dirty)
            return;
        m_phase += 0.045;
        if (m_phase >= 1.0)
            m_phase -= 1.0;
        update();
    });
    m_pulse.start(40);
}

void FlatMap::setSelected(int id)
{
    if (m_selected == id)
        return;
    m_selected = id;
    update();
}

void FlatMap::setLocaux(const QList<Local> &list)
{
    m_list = list;
    relayout(true);
}

QRectF FlatMap::currentRect(const Tile &t) const
{
    if (t.isNew || m_t >= 1.0)
        return t.to;
    return QRectF(t.from.left() + (t.to.left() - t.from.left()) * m_t,
                  t.from.top() + (t.to.top() - t.from.top()) * m_t,
                  t.from.width() + (t.to.width() - t.from.width()) * m_t,
                  t.from.height() + (t.to.height() - t.from.height()) * m_t);
}

void FlatMap::relayout(bool animate)
{
    // positions actuelles (pour faire glisser les tuiles qui restent)
    QHash<int, QRectF> previous;
    for (const Tile &t : m_tiles)
        previous.insert(t.l.getId(), currentRect(t));

    const qreal W = width() > 40 ? width() : 320;
    const qreal pad = m_compact ? 8 : 14;
    const qreal gap = m_compact ? 5 : 10;
    const int cols = m_compact ? 6 : 8;
    const qreal tileH = m_compact ? 30 : 62;
    const qreal titleH = m_compact ? 22 : 30;
    const qreal unit = (W - 2 * pad - gap * (cols - 1)) / cols;

    // etages : le plus haut en premier (comme un batiment vu de face)
    QList<int> floors;
    {
        QSet<int> seen;
        for (const Local &l : m_list) {
            if (!seen.contains(l.getFloor())) {
                seen.insert(l.getFloor());
                floors.append(l.getFloor());
            }
        }
        std::sort(floors.begin(), floors.end(), [](int a, int b) { return a > b; });
    }

    QList<Tile> tiles;
    QList<FloorBox> boxes;
    qreal y = 0;
    for (int f : floors) {
        FloorBox fb;
        fb.floor = f;
        const qreal top = y;
        qreal rowY = top + titleH;
        int col = 0;
        for (const Local &l : m_list) {
            if (l.getFloor() != f)
                continue;
            ++fb.rooms;
            if (l.getOccupancy() > 0)
                ++fb.busy;
            const int span = qMin(cols, l.getCapacity() >= 8 ? 2 : 1);
            if (col + span > cols) {
                col = 0;
                rowY += tileH + gap;
            }
            Tile t;
            t.l = l;
            t.to = QRectF(pad + col * (unit + gap), rowY, unit * span + gap * (span - 1), tileH);
            if (previous.contains(l.getId()) && animate) {
                t.from = previous.value(l.getId());
                t.isNew = false;
            } else if (previous.contains(l.getId())) {
                t.from = t.to;
                t.isNew = false;
            } else {
                t.from = t.to;
                t.isNew = animate;
            }
            tiles.append(t);
            col += span;
        }
        const qreal bottom = rowY + tileH + pad;
        fb.box = QRectF(0, top, W, bottom - top);
        boxes.append(fb);
        y = bottom + 10;
    }

    m_tiles = tiles;
    m_floors = boxes;
    setMinimumHeight(int(qMax<qreal>(40.0, y - 10)) + 2);

    if (animate && Theme::animations) {
        m_anim->stop();
        m_t = 0.0;
        m_anim->start();
    } else {
        m_anim->stop();
        m_t = 1.0;
        for (Tile &t : m_tiles) {
            t.isNew = false;
            t.from = t.to;
        }
    }
    update();
}

void FlatMap::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    if (e->size().width() != e->oldSize().width())
        relayout(false);
}

int FlatMap::tileAt(const QPoint &p) const
{
    for (const Tile &t : m_tiles)
        if (t.to.contains(p))
            return t.l.getId();
    return 0;
}

void FlatMap::mouseMoveEvent(QMouseEvent *e)
{
    const int id = tileAt(e->position().toPoint());
    if (id != m_hover) {
        m_hover = id;
        setCursor(id ? Qt::PointingHandCursor : Qt::ArrowCursor);
        QString tip;
        for (const Tile &t : m_tiles) {
            if (t.l.getId() == id) {
                if (t.l.estStock() || t.l.aTemperature())
                    tip = QStringLiteral("%1 — %2\nTempérature %3%4")
                              .arg(t.l.getName(), t.l.stateText(), t.l.texteTemperature(),
                                   t.l.alerteTemperature() ? QStringLiteral("\n⚠ HORS INTERVALLE") : QString());
                else
                    tip = QStringLiteral("%1 — %2 (%3/%4)")
                              .arg(t.l.getName(), t.l.stateText())
                              .arg(t.l.getOccupancy())
                              .arg(t.l.getCapacity());
                break;
            }
        }
        setToolTip(tip);
        update();
    }
    QWidget::mouseMoveEvent(e);
}

void FlatMap::leaveEvent(QEvent *e)
{
    if (m_hover) {
        m_hover = 0;
        update();
    }
    QWidget::leaveEvent(e);
}

void FlatMap::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) {
        const int id = tileAt(e->position().toPoint());
        if (id)
            emit roomClicked(id);
    }
    QWidget::mousePressEvent(e);
}

void FlatMap::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    // blocs d'etage
    for (const FloorBox &fb : m_floors) {
        QPainterPath path;
        path.addRoundedRect(fb.box.adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
        p.fillPath(path, Theme::TealXL);
        p.setPen(QPen(QColor(0xb9, 0xd4, 0xda), 1.6));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);

        QFont tf = Theme::font(m_compact ? 7.0 : 8.5, true);
        tf.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
        p.setFont(tf);
        p.setPen(Theme::Muted);
        const QString name = fb.floor == 0 ? QStringLiteral("REZ-DE-CHAUSSÉE")
                                           : QStringLiteral("ÉTAGE %1").arg(fb.floor);
        const qreal pad = m_compact ? 10 : 16;
        p.drawText(QRectF(pad, fb.box.top() + 4, fb.box.width() - 2 * pad, m_compact ? 18 : 24),
                   Qt::AlignVCenter | Qt::AlignLeft, name);
        QFont cf = Theme::font(m_compact ? 7.0 : 8.5);
        p.setFont(cf);
        p.drawText(QRectF(pad, fb.box.top() + 4, fb.box.width() - 2 * pad, m_compact ? 18 : 24),
                   Qt::AlignVCenter | Qt::AlignRight,
                   QStringLiteral("%1 local(aux) · %2 occupé(s)").arg(fb.rooms).arg(fb.busy));
    }

    // tuiles
    for (const Tile &t : m_tiles) {
        QRectF r = currentRect(t);
        qreal opacity = 1.0;
        if (t.isNew) {
            const qreal s = qMax<qreal>(0.01, m_t);
            const QPointF c = r.center();
            r = QRectF(c.x() - r.width() * s / 2, c.y() - r.height() * s / 2, r.width() * s, r.height() * s);
            opacity = m_t;
        }
        if (t.l.getId() == m_hover)
            r.adjust(-1.5, -1.5, 1.5, 1.5);

        p.setOpacity(opacity);
        QColor base;
        switch (t.l.state()) {
        case RoomState::Available:    base = QColor(0x4a, 0xa5, 0x7a); break;
        case RoomState::Occupied:     base = QColor(0x5b, 0x76, 0xc9); break;
        case RoomState::OutOfService: base = QColor(0xa9, 0xb4, 0xb8); break;
        case RoomState::ToClean:      base = QColor(0xd0, 0x5a, 0x55); break;
        }
        const bool alerteT = t.l.alerteTemperature();
        if (alerteT)                   // salle de stock hors intervalle : rouge vif qui clignote
            base = Theme::animations ? Theme::lerp(QColor(0xc6, 0x28, 0x28), QColor(0xe5, 0x73, 0x73),
                                                   0.5 + 0.5 * qSin(m_phase * 2 * M_PI))
                                     : QColor(0xc6, 0x28, 0x28);
        if (t.l.getId() == m_hover)
            base = base.lighter(112);

        p.setPen(Qt::NoPen);
        p.setBrush(base);
        p.drawRoundedRect(r, m_compact ? 6 : 10, m_compact ? 6 : 10);

        // nom
        p.setPen(Qt::white);
        const QFont nf = Theme::font(m_compact ? 7.0 : 9.0, true);
        p.setFont(nf);
        const QRectF textR = r.adjusted(4, m_compact ? 0 : 6, -4, m_compact ? 0 : -22);
        p.drawText(textR, Qt::AlignCenter,
                   QFontMetricsF(nf).elidedText(t.l.getName(), Qt::ElideRight, textR.width()));
        if (!m_compact) {
            const QFont sf = Theme::font(8.0);
            p.setFont(sf);
            QColor soft = Qt::white;
            soft.setAlphaF(0.85);
            p.setPen(soft);
            const QString info = t.l.estStock()
                ? (t.l.aTemperature() ? QStringLiteral("%1%2 °C").arg(alerteT ? QStringLiteral("⚠ ") : QString())
                                                                   .arg(t.l.getTemperature(), 0, 'f', 1)
                                      : QStringLiteral("Stock · — °C"))
                : QStringLiteral("%1/%2 · %3").arg(t.l.getOccupancy()).arg(t.l.getCapacity()).arg(t.l.stateText());
            p.drawText(QRectF(r.left() + 4, r.bottom() - 24, r.width() - 8, 18), Qt::AlignCenter, info);
        }

        // alerte temperature : triangle "!" en haut a gauche
        if (alerteT && opacity > 0.5) {
            const qreal sz = m_compact ? 9 : 13;
            const QPointF a(r.left() + 6 + sz / 2, r.top() + 5);
            QPolygonF tri;
            tri << a << QPointF(a.x() - sz / 2, a.y() + sz) << QPointF(a.x() + sz / 2, a.y() + sz);
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::white);
            p.drawPolygon(tri);
            p.setPen(QColor(0xc6, 0x28, 0x28));
            p.setFont(Theme::font(m_compact ? 6.0 : 8.0, true));
            p.drawText(QRectF(a.x() - sz / 2, a.y() + 1, sz, sz), Qt::AlignCenter, QStringLiteral("!"));
        }

        // selection
        if (t.l.getId() == m_selected) {
            p.setPen(QPen(Theme::Orange, 3));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(r.adjusted(-2, -2, 2, 2), m_compact ? 7 : 11, m_compact ? 7 : 11);
        }

        // local a nettoyer : point clignotant
        if (t.l.getEtat() == Local::ANettoyer && opacity > 0.5) {
            const QPointF c(r.right() - 7, r.top() + 7);
            if (Theme::animations) {
                const qreal ring = 4.0 + 7.0 * m_phase;
                QColor rc = Theme::Red;
                rc.setAlphaF(0.55 * (1.0 - m_phase));
                p.setPen(Qt::NoPen);
                p.setBrush(rc);
                p.drawEllipse(c, ring, ring);
            }
            p.setPen(QPen(Theme::Red, 2));
            p.setBrush(Qt::white);
            p.drawEllipse(c, 3.5, 3.5);
        }
        p.setOpacity(1.0);
    }
}
