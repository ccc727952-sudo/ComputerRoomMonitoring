#include "mainwindow.h"
#include <QApplication>
#include <QFile>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QFile qssFile(":/style.qss");
    if (qssFile.open(QFile::ReadOnly | QFile::Text)) {
        a.setStyleSheet(qssFile.readAll());
        qssFile.close();
    } else {
        qDebug() << "Failed to load stylesheet!";
    }
    MainWindow w;
    w.show();
    return a.exec();
}