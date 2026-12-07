#include "statscurvewidget.h"

#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QToolTip>
#include <QtMath>
#include <algorithm>

StatsCurveWidget::StatsCurveWidget(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setAttribute(Qt::WA_StyledBackground, false);
}

void StatsCurveWidget::setData(const QStringList &labels, const QVector<int> &values, const QString &title)
{
    m_labels = labels;
    m_values = values;
    m_title = title;
    m_seriesNames.clear();
    m_seriesValues.clear();
    m_seriesColors.clear();
    m_hover = -1;
    update();
}

void StatsCurveWidget::setSeriesData(const QStringList &labels, const QStringList &names,
                                     const QVector<QVector<int>> &values, const QString &title)
{
    m_labels = labels;
    m_seriesNames = names;
    m_seriesValues = values;
    m_seriesColors.clear();
    const QVector<QColor> palette = { QColor("#1E5A68"), QColor("#D46A45"), QColor("#6D8F3D"),
        QColor("#8056A1"), QColor("#D39A22"), QColor("#3979B8"), QColor("#C24E76"), QColor("#3A9B8F"),
        QColor("#7A6B58"), QColor("#5966B3"), QColor("#A34D2C"), QColor("#718C9B") };
    for (int i = 0; i < names.size(); ++i)
        m_seriesColors << palette[i % palette.size()];
    m_values.clear();
    for (const auto &series : values)
        for (int v : series) m_values << v;
    m_title = title;
    m_hover = -1;
    update();
}

static int niceMax(int v)
{
    return qMax(4, ((qMax(0, v) + 3) / 4) * 4);
}

QPointF StatsCurveWidget::pointAt(int i, const QRectF &plot, int maxY) const
{
    const int n = m_labels.size();
    const qreal x = n > 1 ? plot.left() + plot.width() * i / (n - 1) : plot.center().x();
    const qreal y = plot.bottom() - plot.height() * m_values[i] / qreal(maxY);
    return QPointF(x, y);
}

void StatsCurveWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#FFFFFF"));
    p.setPen(QPen(QColor("#D7E9ED"), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);

    p.setPen(QColor("#176078"));
    QFont tf = font(); tf.setPointSize(10); tf.setBold(true);
    p.setFont(tf);
    p.drawText(QRectF(16, 8, width() - 32, 24), Qt::AlignLeft | Qt::AlignVCenter, m_title);

    if (m_values.isEmpty()) {
        p.setPen(QColor("#78909C"));
        p.drawText(rect(), Qt::AlignCenter, "Aucune donnée");
        return;
    }

    const QRectF plot(46, 44, width() - 46 - 24, height() - 44 - 36);
    const int maxY = niceMax(*std::max_element(m_values.begin(), m_values.end()));

    QFont sf = font(); sf.setPointSize(8); sf.setBold(false);
    p.setFont(sf);
    const int ticks = 4;
    for (int t = 0; t <= ticks; ++t) {
        const qreal y = plot.bottom() - plot.height() * t / ticks;
        p.setPen(QPen(QColor("#E4EEF1"), 1));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(QColor("#78909C"));
        p.drawText(QRectF(0, y - 9, plot.left() - 8, 18), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(maxY * (t / qreal(ticks))));
    }

    const int n = m_labels.size();
    // étiquettes de l'axe X (on en saute si trop serrées)
    const int skip = qMax(1, qCeil(n / qMax(1.0, plot.width() / 52.0)));
    for (int i = 0; i < n; ++i) {
        if (i % skip) continue;
        const QPointF pt = pointAt(i, plot, maxY);
        p.setPen(QColor("#557783"));
        p.drawText(QRectF(pt.x() - 30, plot.bottom() + 8, 60, 18), Qt::AlignCenter,
                   p.fontMetrics().elidedText(m_labels.value(i), Qt::ElideRight, 60));
    }

    const int seriesCount = m_seriesValues.size();
    if (seriesCount == 0) {
        QVector<QPointF> pts;
        for (int i = 0; i < n; ++i) pts << pointAt(i, plot, maxY);
        QPainterPath line; line.moveTo(pts[0]);
        for (int i = 1; i < n; ++i) line.lineTo(pts[i]);
        p.setBrush(Qt::NoBrush); p.setPen(QPen(QColor("#1E5A68"), 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(line);
        for (int i = 0; i < n; ++i) {
            const bool h = i == m_hover;
            p.setPen(QPen(QColor("#1E5A68"), 2)); p.setBrush(h ? QColor("#1E5A68") : QColor("#FFFFFF"));
            p.drawEllipse(pts[i], h ? 6.0 : 4.0, h ? 6.0 : 4.0);
            if (m_values[i] > 0 || h) { p.setPen(QColor("#176078")); p.drawText(QRectF(pts[i].x()-20, pts[i].y()-24,40,16), Qt::AlignCenter, QString::number(m_values[i])); }
        }
        return;
    }

    // All diagnostic series share one scale and are drawn by default.
    for (int s = 0; s < seriesCount; ++s) {
        const auto &values = m_seriesValues[s];
        if (values.isEmpty()) continue;
        QVector<QPointF> pts;
        for (int i = 0; i < values.size(); ++i) {
            const qreal x = values.size() > 1 ? plot.left() + plot.width() * i / (values.size() - 1) : plot.center().x();
            const qreal y = plot.bottom() - plot.height() * values[i] / qreal(maxY);
            pts << QPointF(x, y);
        }
        QPainterPath line; line.moveTo(pts[0]);
        for (int i = 1; i < pts.size(); ++i) line.lineTo(pts[i]);
        const QColor color = m_seriesColors.value(s, QColor("#1E5A68"));
        p.setBrush(Qt::NoBrush); p.setPen(QPen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.drawPath(line);
        for (const QPointF &pt : pts) { p.setPen(Qt::NoPen); p.setBrush(color); p.drawEllipse(pt, 3.2, 3.2); }
    }
}

void StatsCurveWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (!m_seriesValues.isEmpty()) {
        const QRectF area(46, 44, width() - 70, height() - 80);
        if (m_labels.isEmpty() || !area.contains(e->position())) {
            QToolTip::hideText();
            return;
        }
        const int index = qBound(0, qRound((e->position().x() - area.left()) / area.width()
                                           * (m_labels.size() - 1)), int(m_labels.size()) - 1);
        QStringList values{m_labels[index]};
        for (int i = 0; i < m_seriesValues.size(); ++i)
            values << QString("%1 : %2").arg(m_seriesNames.value(i)).arg(m_seriesValues[i].value(index));
        QToolTip::showText(e->globalPosition().toPoint(), values.join('\n').toHtmlEscaped().replace('\n', "<br>"), this);
        return;
    }
    if (m_values.isEmpty()) return;
    const QRectF plot(46, 44, width() - 46 - 24, height() - 44 - 36);
    const int maxY = niceMax(*std::max_element(m_values.begin(), m_values.end()));
    int best = -1; qreal bestD = 14;
    for (int i = 0; i < m_values.size(); ++i) {
        const qreal d = QLineF(pointAt(i, plot, maxY), e->position()).length();
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best != m_hover) {
        m_hover = best;
        update();
    }
    if (best >= 0)
        QToolTip::showText(e->globalPosition().toPoint(),
                           QString("%1 : %2 cas").arg(m_labels.value(best)).arg(m_values[best]), this);
    else
        QToolTip::hideText();
}

void StatsCurveWidget::leaveEvent(QEvent *)
{
    m_hover = -1;
    update();
}
