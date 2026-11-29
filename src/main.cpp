#include "ui/MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // 初始化环境，并提供整个程序的主事件循环。
    MainWindow window;
    window.show();
    return app.exec();
    // exec() 是 Qt 提供的主事件循环入口，用于进入主事件循环，持续等待并分发事件
}






