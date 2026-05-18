#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("孟德尔遗传定律模拟");

    MainWindow w;
    w.show();

    return app.exec();
}
