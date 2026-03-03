#include "AnalogGauge.h"

#include <QPainter>
#include <QtMath>

AnalogGauge::AnalogGauge(QWidget *parent)
    : QWidget(parent)
    , m_min(0.01)   // 0.01 µSv/h
    , m_max(1000.0) // 1000 µSv/h
    , m_value(0.01)
{
    setMinimumSize(160, 160);
}

void AnalogGauge::setRange(double minValue, double maxValue)
{
    if (minValue <= 0.0 || maxValue <= minValue)
        return;
    m_min = minValue;
    m_max = maxValue;
    if (m_value < m_min)
        m_value = m_min;
    if (m_value > m_max)
        m_value = m_max;
    update();
}

void AnalogGauge::setValue(double value)
{
    if (value <= 0.0) {
        m_value = m_min;
    } else if (value < m_min) {
        m_value = m_min;
    } else if (value > m_max) {
        m_value = m_max;
    } else {
        m_value = value;
    }
    update();
}

void AnalogGauge::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int side = qMin(width(), height());
    p.translate(width() / 2.0, height() / 2.0);
    p.scale(side / 200.0, side / 200.0); // wirtualny układ 200x200

    const double startAngleDeg = 210.0; // lewa strona
    const double endAngleDeg = -30.0;   // prawa strona

    auto valueToAngle = [&](double v) -> double {
        const double logMin = qLn(m_min);
        const double logMax = qLn(m_max);
        double lv = qLn(qMax(v, m_min));
        double t = (lv - logMin) / (logMax - logMin);
        t = qBound(0.0, t, 1.0);
        return startAngleDeg + t * (endAngleDeg - startAngleDeg);
    };

    // tło
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(30, 30, 30));
    p.drawEllipse(QPointF(0, 0), 95, 95);

    // skala (łuk)
    p.setPen(QPen(Qt::lightGray, 3));
    QRectF arcRect(-80, -80, 160, 160);
    p.drawArc(arcRect, static_cast<int>((90 - startAngleDeg) * 16),
              static_cast<int>((startAngleDeg - endAngleDeg) * 16));

    // główne znaczniki dla dekad logarytmicznych
    p.setPen(QPen(Qt::white, 2));
    const double decades[] = {0.01, 0.1, 1.0, 10.0, 100.0, 1000.0};
    for (double d : decades) {
        if (d < m_min || d > m_max)
            continue;
        const double angle = qDegreesToRadians(valueToAngle(d));
        const double cosA = qCos(angle);
        const double sinA = qSin(angle);
        const double r1 = 70.0;
        const double r2 = 80.0;
        QPointF p1(r1 * cosA, -r1 * sinA);
        QPointF p2(r2 * cosA, -r2 * sinA);
        p.drawLine(p1, p2);

        // opisy dekad
        QString label;
        if (d < 1.0)
            label = QString::number(d, 'f', 2);
        else
            label = QString::number(d, 'g', 3);

        const double rt = 55.0;
        QPointF pt(rt * cosA, -rt * sinA);

        QFont f = p.font();
        f.setPointSize(7);
        p.setFont(f);
        p.drawText(QRectF(pt.x() - 12, pt.y() - 8, 24, 16),
                   Qt::AlignCenter, label);
    }

    // wskazówka
    const double angle = qDegreesToRadians(valueToAngle(m_value));
    p.setPen(QPen(Qt::red, 3));
    const double rNeedle = 75.0;
    QPointF p1(0, 0);
    QPointF p2(rNeedle * qCos(angle), -rNeedle * qSin(angle));
    p.drawLine(p1, p2);

    // środek
    p.setBrush(Qt::red);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(0, 0), 4, 4);

    // podpis
    p.setPen(Qt::white);
    QFont f = p.font();
    f.setPointSize(8);
    p.setFont(f);
    p.drawText(QRectF(-60, 40, 120, 20), Qt::AlignCenter, tr("µSv/h (log)"));
}

