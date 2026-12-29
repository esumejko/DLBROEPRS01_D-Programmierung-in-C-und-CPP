#include "mainwindow.h"
#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("ArduinoTaschenrechner");
    QApplication::setApplicationDisplayName("Arduino Taschenrechner");
    QApplication::setWindowIcon(QIcon(":/icons/Logo512x512.png"));
    MainWindow w;
    w.show();
    return QApplication::exec();
}
