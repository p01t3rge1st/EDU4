#pragma once

#include <QWidget>

class AnalogGauge : public QWidget
{
    Q_OBJECT

public:
    explicit AnalogGauge(QWidget *parent = nullptr);

    void setRange(double minValue, double maxValue); // w µSv/h, logarytmiczna skala
    void setValue(double value);                     // w µSv/h

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    double m_min;
    double m_max;
    double m_value;
};

