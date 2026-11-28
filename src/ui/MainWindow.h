#pragma once

#include "network/TcpSession.h"

#include <QMainWindow>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
struct BenchmarkStats;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    QGroupBox *createConnectionGroup();
    QGroupBox *createTransferGroup();
    QGroupBox *createBenchmarkGroup();
    QGroupBox *createLogGroup();
    void setupConnections();

    void appendLog(const QString &message);
    void updateConnectionUi(TcpSession::State state);
    void setBenchmarkRunning(bool running);
    void updateBenchmarkStats(const BenchmarkStats &stats);

    QLineEdit *hostInput_ = nullptr;
    QSpinBox *portInput_ = nullptr;
    QPushButton *connectButton_ = nullptr;
    QPushButton *disconnectButton_ = nullptr;
    QLabel *connectionStatus_ = nullptr;

    QComboBox *modeBox_ = nullptr;
    QComboBox *commandBox_ = nullptr;
    QCheckBox *hexBox_ = nullptr;
    QPlainTextEdit *sendInput_ = nullptr;
    QPushButton *sendButton_ = nullptr;

    QSpinBox *connectionCount_ = nullptr;
    QSpinBox *roundsPerConnection_ = nullptr;
    QSpinBox *payloadSize_ = nullptr;
    QPushButton *startButton_ = nullptr;
    QPushButton *stopButton_ = nullptr;
    QLabel *successLabel_ = nullptr;
    QLabel *failureLabel_ = nullptr;
    QLabel *qpsLabel_ = nullptr;
    QLabel *rttLabel_ = nullptr;

    QPlainTextEdit *logView_ = nullptr;
    QPushButton *clearLogButton_ = nullptr;
};
