#include "MainWindow.h"

#include "BenchmarkWorker.h"
#include "BenchmarkManager.h"
#include "ProtocolCodec.h"
#include "HexCodec.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QObject>
#include <QString>
#include <QThread>

#include <limits>

//SSH 测试可以 ssh -N -L 18080:127.0.0.1:8080 tencent-cpp

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    tcpsession=new TcpSession(this);

    setWindowTitle(tr("TCP 调试与并发压测客户端"));
    // tr()用于翻译成不同语言，固定的用户界面文字，通常使用 tr()
    auto *central = new QWidget(this);
    setCentralWidget(central);
    // 创建QWidget，并作为中央工作区域的容器
    auto *layout = new QVBoxLayout(central);
    // Layout 是 Qt 用来自动安排控件位置和尺寸的机制
    // QVBoxLayout — 垂直布局
    // QHBoxLayout—水平布局
    // QGridLayout— 网格布局
    layout->addWidget(createConnectionGroup());
    layout->addWidget(createTransferGroup());
    layout->addWidget(createBenchmarkGroup());
    layout->addWidget(createLogGroup(), 1);
    // 这里的 1 是 stretch（伸缩因子）。
    // 它表示当窗口有额外的垂直空间时，日志区域可以获得额外空间。
    // 其他三个区域没有指定伸缩因子，默认是 0。

    createBenchmarkThread();
    updateConnectionUi(TcpSession::State::Disconnected);
    setBenchmarkRunning(false);
    updateBenchmarkStats({});
    setupConnections();
    resize(860, 620);
   
}

MainWindow::~MainWindow()
{
    // 退出请求在压测线程处理，收尾和 quit() 都不依赖主线程继续分发事件。
    QMetaObject::invokeMethod(manager_, &BenchmarkManager::shutdown, Qt::QueuedConnection);
    thread_->wait();
}

QGroupBox *MainWindow::createConnectionGroup()
{
    auto *group = new QGroupBox(tr("连接"));
    // QGroupBox一个框，并显示标题
    auto *row = new QHBoxLayout(group);
    // 创建水平布局
    hostInput_ = new QLineEdit(QStringLiteral("127.0.0.1"), group);
    // 文本输入框
    portInput_ = new QSpinBox(group);
    // 整数输入框
    portInput_->setRange(1, 65535);
    portInput_->setValue(8080);

    connectButton_ = new QPushButton(tr("连接"), group);
    disconnectButton_ = new QPushButton(tr("断开"), group);
    connectionStatus_ = new QLabel(group);

    row->addWidget(new QLabel(tr("IP"), group));
    row->addWidget(hostInput_, 1);
    row->addWidget(new QLabel(tr("端口"), group));
    row->addWidget(portInput_);
    row->addSpacing(8);
    row->addWidget(connectButton_);
    row->addWidget(disconnectButton_);
    row->addSpacing(8);
    row->addWidget(new QLabel(tr("状态"), group));
    row->addWidget(connectionStatus_);
    return group;
}

QGroupBox *MainWindow::createTransferGroup()
{
    auto *group = new QGroupBox(tr("收发"));
    auto *layout = new QVBoxLayout(group);
    auto *options = new QHBoxLayout;
    // 我们给整个收发区域设置了一个垂直布局。

    // 但其中的选项栏又使用了水平布局。

    // 也就是说，Qt 允许布局嵌套。
    modeBox_ = new QComboBox(group);
    modeBox_->addItem(tr("Raw 原始字节流"), static_cast<int>(ProtocolCodec::Mode::Raw));
    modeBox_->addItem(tr("Frame 自定义协议帧"), static_cast<int>(ProtocolCodec::Mode::Frame));
    // QComboBox 下拉选择框，第一个参数是显示的文字，第2个参数是关联的数据,可通过modeBox_->currentData()获取
    commandBox_ = new QComboBox(group);
    
    commandBox_->addItem(QStringLiteral("Echo"), static_cast<int>(ProtocolCodec::Command::Echo));
    commandBox_->addItem(QStringLiteral("Ping"), static_cast<int>(ProtocolCodec::Command::Ping));
    commandBox_->addItem(QStringLiteral("Stats"), static_cast<int>(ProtocolCodec::Command::Stats));
    commandBox_->setToolTip(tr("命令字用于 Frame 模式"));
    hexBox_ = new QCheckBox(tr("HEX"), group);
    // HEX模式，它允许用户直接指定底层字节，而不必局限于合法的 UTF-8 文本。

    connect(modeBox_, &QComboBox::activated, this, [this](int index)
    {
        tcpsession->changeMode(index);
    });

    connect(commandBox_, &QComboBox::activated, this, [this](int index)
    {
        tcpsession->setProtocol(index);
    });
    // Signal 发射时传出什么参数，Slot（包括 Lambda 表达式）的参数列表就原封不动地接收什么参数。
    connect(hexBox_,&QCheckBox::toggled, this,[this]()
    {
        tcpsession->changeHexState();
    });


    options->addWidget(new QLabel(tr("协议模式"), group));
    options->addWidget(modeBox_);
    options->addSpacing(8);
    options->addWidget(new QLabel(tr("命令字"), group));
    options->addWidget(commandBox_);
    options->addWidget(hexBox_);
    options->addStretch();
    layout->addLayout(options);

    auto *entry = new QHBoxLayout;
    sendInput_ = new QPlainTextEdit(group);
    sendInput_->setAccessibleName(tr("发送内容"));
    sendInput_->setPlaceholderText(tr("输入要发送的文本或 HEX 字节"));
    sendInput_->setTabChangesFocus(true);
    sendInput_->setMaximumHeight(84);
    sendButton_ = new QPushButton(tr("发送"), group);
    entry->addWidget(sendInput_, 1);
    entry->addWidget(sendButton_, 0, Qt::AlignBottom);
    layout->addLayout(entry);
    return group;
}

QGroupBox *MainWindow::createBenchmarkGroup()
{
    auto *group = new QGroupBox(tr("并发压测"));
    auto *layout = new QVBoxLayout(group);
    auto *inputs = new QHBoxLayout;
    const BenchmarkConfig defaults;
    connectionCount_ = new QSpinBox(group);
    connectionCount_->setRange(1, std::numeric_limits<int>::max());
    connectionCount_->setValue(defaults.connectionCount);
    roundsPerConnection_ = new QSpinBox(group);
    roundsPerConnection_->setRange(1, std::numeric_limits<int>::max());
    roundsPerConnection_->setValue(defaults.roundsPerConnection);
    payloadSize_ = new QSpinBox(group);
    payloadSize_->setRange(BenchmarkConfig::kMinPayloadBytes, BenchmarkConfig::kMaxPayloadBytes);
    payloadSize_->setSingleStep(BenchmarkConfig::kPayloadStep);
    payloadSize_->setValue(defaults.payloadBytes);
    startButton_ = new QPushButton(tr("开始压测"), group);
    stopButton_ = new QPushButton(tr("停止压测"), group);

    inputs->addWidget(new QLabel(tr("并发连接数"), group));
    inputs->addWidget(connectionCount_);
    inputs->addWidget(new QLabel(tr("单连接轮数"), group));
    inputs->addWidget(roundsPerConnection_);
    inputs->addWidget(new QLabel(tr("载荷大小（字节）"), group));
    inputs->addWidget(payloadSize_);
    inputs->addStretch();
    inputs->addWidget(startButton_);
    inputs->addWidget(stopButton_);
    layout->addLayout(inputs);

    auto *results = new QHBoxLayout;
    successLabel_ = new QLabel(group);
    failureLabel_ = new QLabel(group);
    qpsLabel_ = new QLabel(group);
    rttLabel_ = new QLabel(group);
    results->addWidget(successLabel_, 1);
    results->addWidget(failureLabel_, 1);
    results->addWidget(qpsLabel_, 1);
    results->addWidget(rttLabel_, 1);
    layout->addLayout(results);
    return group;
}

QGroupBox *MainWindow::createLogGroup()
{
    auto *group = new QGroupBox(tr("日志"));
    auto *layout = new QVBoxLayout(group);
    logView_ = new QPlainTextEdit(group);
    logView_->setAccessibleName(tr("收发日志"));
    logView_->setReadOnly(true);
    logView_->setMaximumBlockCount(2000);
    clearLogButton_ = new QPushButton(tr("清空日志"), group);
    layout->addWidget(logView_, 1);
    layout->addWidget(clearLogButton_, 0, Qt::AlignRight);
    return group;
}

void MainWindow::setupConnections()
{
    connect(clearLogButton_, &QPushButton::clicked,
            logView_, &QPlainTextEdit::clear);//清空日志
    // 实际使用了信号与槽机制，按照如下的格式组织：
    // connect(
    //     信号发送者,
    //     &发送者类型::信号函数,
// (注意，这个不是真的函数，只需要用类：：成员函数的方式表示即可，不需要具体的对象。)
    //     接收者,
    //     &接收者类型::槽函数
    //     ); 这里对应的就是清空日志的按钮和日志框的清空操作。

    // 连接服务器
    connect(connectButton_, &QPushButton::clicked, this, [this]()
    {
        tcpsession->connectToServer(
            hostInput_->text().trimmed(),
            static_cast<quint16>(portInput_->value())
            );
    });

    // 断开连接
    connect(disconnectButton_, &QPushButton::clicked,
            tcpsession, &TcpSession::disconnectFromServer);

    // 发送文本
    connect(sendButton_, &QPushButton::clicked, this, [this]()
    {
        QByteArray bytes = sendInput_->toPlainText().toUtf8();

        if (tcpsession->GetMode()==ProtocolCodec::Mode::Raw)
        {
            appendLog(QStringLiteral("SEND_RAW: %1")
                          .arg(QString::fromUtf8(bytes)));

            tcpsession->sendRaw(bytes);
        }
        else
        {
            appendLog(QStringLiteral("SEND_FRAME: %1")
                          .arg(QString::fromUtf8(bytes)));
            tcpsession->sendFrame(bytes);
        }
    });

    // 更新连接状态
    connect(tcpsession, &TcpSession::stateChanged,
            this, &MainWindow::updateConnectionUi);

    // 书写任意日志数据
    connect(tcpsession,&TcpSession::writeLog,
            this,&MainWindow::appendLog);

    // 链接协议错误和日志的书写
    connect(tcpsession, &TcpSession::errorOccurred,
            this, &MainWindow::appendLog);

    // 压测按钮，注意槽需要是bool类型的传入参数，和信号的参数一致
    connect(startButton_, &QPushButton::clicked, this, [this]()
    {
        BenchmarkConfig config;

        config.host = hostInput_->text().trimmed();
        config.port = static_cast<quint16>(portInput_->value());
        config.connectionCount = connectionCount_->value();
        config.roundsPerConnection = roundsPerConnection_->value();
        config.payloadBytes = payloadSize_->value();

        emit startBenchmark(config);
    });

    // 压测停止按钮，注意槽需要是bool类型的传入参数，和信号的参数一致
    connect(stopButton_, &QPushButton::clicked, this, [this]()
    {
        emit stopBenchmark();
    });

    // 压测工作线程写日志的功能
    connect(manager_,&BenchmarkManager::writeLog,
            this, &MainWindow::appendLog);

    // 压测连接服务器失败处理
    connect(manager_, &BenchmarkManager::errorOccurred, 
              this, &MainWindow::appendLog);

    // 压测结束数据上传
    connect(manager_,&BenchmarkManager::updateStats,
        this,&MainWindow::updateBenchmarkStats);

    // 更新压测按钮 UI
    connect(manager_, &BenchmarkManager::runningChanged,
        this, &MainWindow::setBenchmarkRunning);
}

void MainWindow::createBenchmarkThread()
{
    thread_ = new QThread(this);
    manager_ = new BenchmarkManager; 
    manager_->moveToThread(thread_);
    // Manager 和它创建的 Worker 都在压测线程中销毁。
    connect(thread_, &QThread::finished, manager_, &QObject::deleteLater);

    // 绑定BenchmarkManager的启停
    connect(this,&MainWindow::startBenchmark,
            manager_,&BenchmarkManager::start);
    
    connect(this,&MainWindow::stopBenchmark,
            manager_,&BenchmarkManager::stop);

    thread_->start();
}

void MainWindow::appendLog(const QString &message)
{
    const QString time = HexCodec::formatTimestamp(QDateTime::currentDateTime());
    logView_->appendPlainText(QStringLiteral("[%1] %2").arg(time, message));
}

void MainWindow::updateConnectionUi(TcpSession::State state)
{
    using State = TcpSession::State;
    switch (state) {
    case State::Disconnected:
        connectionStatus_->setText(tr("未连接"));
        break;
    case State::Connecting:
        connectionStatus_->setText(tr("连接中"));
        break;
    case State::Connected:
        connectionStatus_->setText(tr("已连接"));
        break;
    case State::Disconnecting:
        connectionStatus_->setText(tr("断开中"));
        break;
    }

    const bool idle = state == State::Disconnected;
    hostInput_->setEnabled(idle);
    portInput_->setEnabled(idle);
    connectButton_->setEnabled(idle);
    disconnectButton_->setEnabled(state == State::Connecting || state == State::Connected);
    sendButton_->setEnabled(state == State::Connected);
}


void MainWindow::setBenchmarkRunning(bool running)
{
    connectionCount_->setEnabled(!running);
    roundsPerConnection_->setEnabled(!running);
    payloadSize_->setEnabled(!running);
    startButton_->setEnabled(!running);
    stopButton_->setEnabled(running);
}

// 更新控件UI的数据
void MainWindow::updateBenchmarkStats(const BenchmarkStats &stats)
{
    successLabel_->setText(tr("成功数  %1").arg(stats.successCount));
    failureLabel_->setText(tr("失败数  %1").arg(stats.failureCount));
    qpsLabel_->setText(tr("QPS  %1").arg(stats.qps, 0, 'f', 2));
    rttLabel_->setText(tr("平均 RTT  %1 ms").arg(stats.averageRttMs, 0, 'f', 3));
}


void MainWindow::changeHexState()
{
    hexON=!hexON;
}

