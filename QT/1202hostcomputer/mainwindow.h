#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QJsonObject>
#include <QJsonDocument>
#include <QMessageBox>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void refreshPorts();//刷新按钮
    void openOrClosePort();//连接按钮
    void onClearThreshold();//清空按钮
    void onSendThreshold();
    void onSendNetwork();
    void onSerialReadyRead();//串口收到数据时触发

private:
    Ui::MainWindow *ui;
    QSerialPort *serial;

    //发送json数据到串口
    void sendJsonData(const QJsonObject &jsonObj);
};
#endif // MAINWINDOW_H