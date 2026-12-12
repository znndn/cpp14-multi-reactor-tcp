#pragma once

#include "TcpSession.h"
#include "BenchmarkWorker.h"
#include "BenchmarkManager.h"

#include <QMainWindow>
#include <QThread>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
struct BenchmarkStats;
// 前向声明一堆QT控件，便于后续通过指针访问。

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    // qwidget指针指向可能的父窗口
    ~MainWindow() override;
    void changeHexState();


private:
    TcpSession *tcpsession=nullptr;

    QGroupBox *createConnectionGroup();
    QGroupBox *createTransferGroup();
    QGroupBox *createBenchmarkGroup();
    QGroupBox *createLogGroup();
    // 创建四个独立的界面创建函数。
    void setupConnections();
    // 负责建立控件之间的信号与槽连接
    void createBenchmarkThread();

    void appendLog(const QString &message);
    // 添加日志文本
    void onCommandChanged(int newCommand);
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

    // 使用->value()获取输入数值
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
    // 这里是不同的 UI 组件。它前面的类型说明了该 UI 组件的类型，指针所指向的对象会在.cpp中创建。
    // 设置对应的父对象之后，父对象被销毁的时候，QT 会自动销毁它的子对象，不用手动 delete。

    bool hexON=false;

    QThread* thread_ =nullptr;
    BenchmarkManager* manager_=nullptr;

signals:
    void startBenchmark(const BenchmarkConfig & cfg);
    void stopBenchmark();
};
