#include "MainWindow.h"
#include "AnalogGauge.h"

#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_portCombo(nullptr)
    , m_refreshButton(nullptr)
    , m_connectButton(nullptr)
    , m_statusLabel(nullptr)
    , m_cpmLabel(nullptr)
    , m_cpsLabel(nullptr)
    , m_doseLabel(nullptr)
    , m_conversionSpin(nullptr)
    , m_gauge(nullptr)
    , m_chartView(nullptr)
    , m_series(nullptr)
    , m_axisX(nullptr)
    , m_axisY(nullptr)
    , m_logEdit(nullptr)
{
    setupUi();
    connectSignals();
    refreshSerialPorts();
    updateStatus();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);

    auto *topLayout = new QGridLayout();

    auto *portLabel = new QLabel(tr("Port szeregowy:"), central);
    m_portCombo = new QComboBox(central);
    m_refreshButton = new QPushButton(tr("Odśwież"), central);
    m_connectButton = new QPushButton(tr("Połącz"), central);

    auto *cpmTextLabel = new QLabel(tr("CPM (ostatnia minuta):"), central);
    m_cpmLabel = new QLabel(tr("-"), central);

    auto *cpsTextLabel = new QLabel(tr("CPS (ostatnia próbka):"), central);
    m_cpsLabel = new QLabel(tr("-"), central);

    auto *doseTextLabel = new QLabel(tr("Dawka: (µSv/h)"), central);
    m_doseLabel = new QLabel(tr("-"), central);

    auto *convLabel = new QLabel(tr("Wsp. µSv/h na CPS:"), central);
    m_conversionSpin = new QDoubleSpinBox(central);
    m_conversionSpin->setDecimals(6);
    m_conversionSpin->setRange(0.000001, 1.0);
    m_conversionSpin->setSingleStep(0.0001);
    m_conversionSpin->setValue(0.005); // przykładowa wartość, zależna od tuby

    topLayout->addWidget(portLabel, 0, 0);
    topLayout->addWidget(m_portCombo, 0, 1);
    topLayout->addWidget(m_refreshButton, 0, 2);
    topLayout->addWidget(m_connectButton, 0, 3);

    topLayout->addWidget(cpmTextLabel, 1, 0);
    topLayout->addWidget(m_cpmLabel, 1, 1);
    topLayout->addWidget(cpsTextLabel, 1, 2);
    topLayout->addWidget(m_cpsLabel, 1, 3);

    topLayout->addWidget(doseTextLabel, 2, 0);
    topLayout->addWidget(m_doseLabel, 2, 1);
    topLayout->addWidget(convLabel, 2, 2);
    topLayout->addWidget(m_conversionSpin, 2, 3);

    m_statusLabel = new QLabel(tr("Nie połączono"), central);

    // wykres
    m_series = new QLineSeries(this);
    auto *chart = new QChart();
    chart->addSeries(m_series);
    chart->legend()->hide();
    chart->setTitle(tr("CPS w czasie"));

    m_axisX = new QValueAxis(this);
    m_axisX->setTitleText(tr("Czas (s, ostatnie 60 s)"));
    m_axisX->setRange(0.0, 60.0);

    m_axisY = new QValueAxis(this);
    m_axisY->setTitleText(tr("CPS"));
    m_axisY->setRange(0.0, 100.0);

    chart->addAxis(m_axisX, Qt::AlignBottom);
    chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisX);
    m_series->attachAxis(m_axisY);

    m_chartView = new QChartView(chart, central);
    m_chartView->setMinimumHeight(200);

    // analogowy miernik µSv/h (logarytmiczny)
    m_gauge = new AnalogGauge(central);
    m_gauge->setRange(0.01, 1000.0);

    auto *middleLayout = new QHBoxLayout();
    middleLayout->addWidget(m_chartView, 3);
    middleLayout->addWidget(m_gauge, 2);

    m_logEdit = new QPlainTextEdit(central);
    m_logEdit->setReadOnly(true);
    m_logEdit->setMinimumHeight(120);

    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(middleLayout);
    mainLayout->addWidget(m_statusLabel);
    mainLayout->addWidget(new QLabel(tr("Odebrane próbki (licznik Geigera):"), central));
    mainLayout->addWidget(m_logEdit, 1);

    setCentralWidget(central);
    setWindowTitle(tr("Geiger Monitor"));
    resize(900, 600);
}

void MainWindow::connectSignals()
{
    connect(m_refreshButton, &QPushButton::clicked,
            this, &MainWindow::refreshSerialPorts);
    connect(m_connectButton, &QPushButton::clicked,
            this, &MainWindow::toggleConnection);

    connect(&m_serial, &QSerialPort::readyRead,
            this, &MainWindow::handleReadyRead);
}

void MainWindow::refreshSerialPorts()
{
    const QString current = m_portCombo->currentText();

    m_portCombo->clear();
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        QString label = info.portName();
        if (!info.description().isEmpty()) {
            label += QStringLiteral(" (") + info.description() + QStringLiteral(")");
        }
        m_portCombo->addItem(label, info.systemLocation());
    }

    // próbujemy wrócić do poprzedniego wyboru
    int idx = m_portCombo->findText(current);
    if (idx >= 0)
        m_portCombo->setCurrentIndex(idx);
}

void MainWindow::toggleConnection()
{
    if (m_serial.isOpen()) {
        m_serial.close();
        m_connectButton->setText(tr("Połącz"));
        updateStatus();
        return;
    }

    if (m_portCombo->currentIndex() < 0) {
        m_statusLabel->setText(tr("Brak wybranego portu."));
        return;
    }

    const QString systemLocation = m_portCombo->currentData().toString();
    m_serial.setPortName(systemLocation);

    // typowe parametry – dostosuj do swojego licznika
    m_serial.setBaudRate(QSerialPort::Baud9600);
    m_serial.setDataBits(QSerialPort::Data8);
    m_serial.setParity(QSerialPort::NoParity);
    m_serial.setStopBits(QSerialPort::OneStop);
    m_serial.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial.open(QIODevice::ReadOnly)) {
        m_statusLabel->setText(tr("Błąd otwarcia portu: %1").arg(m_serial.errorString()));
        return;
    }

    m_readBuffer.clear();
    m_samples.clear();

    m_connectButton->setText(tr("Rozłącz"));
    updateStatus();
}

void MainWindow::handleReadyRead()
{
    m_readBuffer.append(m_serial.readAll());

    while (true) {
        int newlineIndex = m_readBuffer.indexOf('\n');
        if (newlineIndex < 0)
            break;

        QByteArray line = m_readBuffer.left(newlineIndex);
        m_readBuffer.remove(0, newlineIndex + 1);

        // usuwamy ewentualne CR
        line = line.trimmed();
        if (!line.isEmpty()) {
            processLine(line);
        }
    }
}

void MainWindow::processLine(const QByteArray &line)
{
    bool ok = false;
    const int value = QString::fromLatin1(line).toInt(&ok);
    if (!ok) {
        m_logEdit->appendPlainText(
            tr("[%1] Nieprawidłowa próbka: %2")
                .arg(QDateTime::currentDateTime().toString(Qt::ISODate),
                     QString::fromLatin1(line)));
        return;
    }

    const QDateTime now = QDateTime::currentDateTime();
    m_samples.append({now, value});

    // utrzymujemy okno 60 s
    const QDateTime cutoff = now.addSecs(-60);
    while (!m_samples.isEmpty() && m_samples.first().timestamp < cutoff) {
        m_samples.removeFirst();
    }

    m_logEdit->appendPlainText(
        tr("[%1] %2")
            .arg(now.toString(Qt::ISODate))
            .arg(value));

    // aktualizacja CPM, CPS i dawki
    const double cpm = currentCpm();
    if (cpm >= 0.0) {
        m_cpmLabel->setText(QString::number(cpm, 'f', 1));
    } else {
        m_cpmLabel->setText(tr("-"));
    }

    const double cps = currentCps();
    if (cps >= 0.0) {
        m_cpsLabel->setText(QString::number(cps, 'f', 1));
    } else {
        m_cpsLabel->setText(tr("-"));
    }

    const double dose = currentDoseRate();
    if (dose >= 0.0) {
        m_doseLabel->setText(QString::number(dose, 'g', 4));
        m_gauge->setValue(dose);
    } else {
        m_doseLabel->setText(tr("-"));
        m_gauge->setValue(0.01);
    }

    // aktualizacja wykresu – oś X: sekundy względne (0..60)
    m_series->clear();
    if (!m_samples.isEmpty()) {
        const QDateTime newest = m_samples.last().timestamp;
        double maxCps = 1.0;
        for (const Sample &s : m_samples) {
            const double dt = s.timestamp.msecsTo(newest) / 1000.0;
            const double x = 60.0 - dt;
            if (x < 0.0)
                continue;
            const double y = static_cast<double>(s.counts); // CPS ~ counts/sek
            m_series->append(x, y);
            if (y > maxCps)
                maxCps = y;
        }
        m_axisX->setRange(0.0, 60.0);
        m_axisY->setRange(0.0, qMax(10.0, maxCps * 1.2));
    }

    updateStatus();
}

double MainWindow::currentCpm() const
{
    if (m_samples.isEmpty())
        return -1.0;

    int sum = 0;
    for (const Sample &s : m_samples)
        sum += s.counts;

    // przyjmujemy, że każda linia to jedna sekunda pomiaru
    // CPM ~ suma z ostatnich 60 s
    return static_cast<double>(sum);
}

double MainWindow::currentCps() const
{
    if (m_samples.isEmpty())
        return -1.0;

    // ostatnia próbka traktowana jako CPS (counts w 1 s)
    return static_cast<double>(m_samples.last().counts);
}

double MainWindow::currentDoseRate() const
{
    const double cps = currentCps();
    if (cps < 0.0 || !m_conversionSpin)
        return -1.0;

    const double factor = m_conversionSpin->value(); // µSv/h na CPS
    return cps * factor;
}

void MainWindow::updateStatus()
{
    if (!m_serial.isOpen()) {
        m_statusLabel->setText(tr("Nie połączono"));
        return;
    }

    QString info = tr("Połączono z %1").arg(m_serial.portName());
    info += tr(" | próbki: %1").arg(m_samples.size());
    const double cpm = currentCpm();
    if (cpm >= 0.0) {
        info += tr(" | CPM: %1").arg(QString::number(cpm, 'f', 1));
        const double cps = currentCps();
        if (cps >= 0.0) {
            info += tr(" | CPS: %1").arg(QString::number(cps, 'f', 1));
        }
        const double dose = currentDoseRate();
        if (dose >= 0.0) {
            info += tr(" | µSv/h: %1").arg(QString::number(dose, 'g', 4));
        }
    }
    m_statusLabel->setText(info);
}

