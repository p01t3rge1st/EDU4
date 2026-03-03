#pragma once

#include <QMainWindow>
#include <QSerialPort>
#include <QVector>
#include <QDateTime>

#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

QT_BEGIN_NAMESPACE
class QComboBox;
class QPushButton;
class QLabel;
class QPlainTextEdit;
class QDoubleSpinBox;
QT_END_NAMESPACE

class AnalogGauge;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void refreshSerialPorts();
    void toggleConnection();
    void handleReadyRead();

private:
    void setupUi();
    void connectSignals();
    void updateStatus();
    void processLine(const QByteArray &line);
    double currentCpm() const;
    double currentCps() const;
    double currentDoseRate() const; // µSv/h

    QSerialPort m_serial;
    QByteArray m_readBuffer;

    struct Sample {
        QDateTime timestamp;
        int counts;
    };
    QVector<Sample> m_samples; // sliding window (ostatnie ~60 s)

    QComboBox *m_portCombo;
    QPushButton *m_refreshButton;
    QPushButton *m_connectButton;
    QLabel *m_statusLabel;
    QLabel *m_cpmLabel;
    QLabel *m_cpsLabel;
    QLabel *m_doseLabel;
    QDoubleSpinBox *m_conversionSpin; // µSv/h na CPS
    AnalogGauge *m_gauge;
    QChartView *m_chartView;
    QLineSeries *m_series;
    QValueAxis *m_axisX;
    QValueAxis *m_axisY;
    QPlainTextEdit *m_logEdit;
};

