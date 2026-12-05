#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QIntValidator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    // 初始化 UI (加载 XML 布局)
    ui->setupUi(this);

    serial = new QSerialPort(this);



    // 初始化一些默认值
    ui->cbBaudRate->setCurrentText("115200");
    ui->cbDataBits->setCurrentText("8");

    // 网络配置默认值（打开程序即预填，可直接下发）
    ui->leBackendServer->setText("192.168.137.1"); // 后台服务器
    ui->leMqttServer->setText("192.168.137.1");    // mqtt服务器
    ui->leWifiUser->setText("12345678");           // 该栏实际是 WiFi 密码
    ui->leWifiSsid->setText("cql");                // WiFi 名称

    // 设置 LineEdit 只允许输入数字
    QIntValidator *validator = new QIntValidator(0, 9999, this);//校验规则对象
    ui->leTemp->setValidator(validator);
    ui->leHumidity->setValidator(validator);
    ui->leLight->setValidator(validator);
    ui->leSmoke->setValidator(validator);

    // 刷新可用串口
    refreshPorts();

    // 连接信号槽
    connect(ui->btnRefresh, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(ui->btnConnect, &QPushButton::clicked, this, &MainWindow::openOrClosePort);
    connect(ui->btnClear, &QPushButton::clicked, this, &MainWindow::onClearThreshold);
    connect(ui->btnSendThreshold, &QPushButton::clicked, this, &MainWindow::onSendThreshold);
    connect(ui->btnSendNetwork, &QPushButton::clicked, this, &MainWindow::onSendNetwork);

    //串口收到数据时自动触发接收处理
    connect(serial, &QSerialPort::readyRead, this, &MainWindow::onSerialReadyRead);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onSerialReadyRead()
{
    QByteArray data = serial->readAll();//读出缓冲区中所有数据
    if (data.isEmpty()) return;

    QString text = QString::fromUtf8(data).trimmed();//去掉首尾换行，避免多余空行
    if (!text.isEmpty()) {
        ui->teDebug->append(text);//追加到状态调试栏
    }
}

void MainWindow::refreshPorts()
{
    ui->cbPortName->clear();
    const auto infos = QSerialPortInfo::availablePorts();
    int i=0;
    for (const QSerialPortInfo &info : infos) {

        ui->cbPortName->addItem(info.portName().append("-").append(info.description()));
        ui->cbPortName->setItemData(i++,info.portName());

    }
}

void MainWindow::openOrClosePort()
{
    if (serial->isOpen()) {
        serial->close();
        ui->btnConnect->setText("连接");
        ui->teDebug->append("串口已关闭");
    } else {
        //ui->cbPortName.
        int index=  ui->cbPortName->currentIndex();
        serial->setPortName(ui->cbPortName->itemData(index).toString());
        serial->setBaudRate(ui->cbBaudRate->currentText().toInt());
        serial->setDataBits(static_cast<QSerialPort::DataBits>(ui->cbDataBits->currentText().toInt()));

        // 此处简单处理，默认无校验、1停止位
        serial->setParity(QSerialPort::NoParity);
        serial->setStopBits(QSerialPort::OneStop);

        if (serial->open(QIODevice::ReadWrite)) {
            ui->btnConnect->setText("断开");
            ui->teDebug->append("串口已打开: " + serial->portName());
        } else {
            QMessageBox::critical(this, "错误", "无法打开串口!");
        }
    }
}

void MainWindow::onClearThreshold()
{
    ui->leTemp->clear();
    ui->leHumidity->clear();
    ui->leLight->clear();
    ui->leSmoke->clear();
    ui->chkLcd->setChecked(false);
    ui->chkAlarm->setChecked(false);
    ui->chkAc->setChecked(false);
    ui->chkCurtain->setChecked(false);
}

void MainWindow::onSendThreshold()
{
    // 1. 计算 State 的十进制值
    // 位顺序: [保留...] 窗帘(bit3) 空调(bit2) 告警(bit1) lcd显示(bit0)
    int state = 0;
    if (ui->chkCurtain->isChecked()) state |= (1 << 3); // 8
    if (ui->chkAc->isChecked())      state |= (1 << 2); // 4
    if (ui->chkAlarm->isChecked())   state |= (1 << 1); // 2
    if (ui->chkLcd->isChecked())     state |= (1 << 0); // 1

    // 2. 封装 JSON
    QJsonObject jsonObj;
    jsonObj["configtype"] = 1; // 1 是阈值配置
    jsonObj["state"] = state;  // 十进制值

    // 空输入表示本次不修改该项，不放进JSON，下位机会保留原阈值
    if (!ui->leTemp->text().isEmpty())     jsonObj["temperature"] = ui->leTemp->text().toInt();
    if (!ui->leHumidity->text().isEmpty()) jsonObj["humidity"]    = ui->leHumidity->text().toInt();
    if (!ui->leLight->text().isEmpty())    jsonObj["light"]       = ui->leLight->text().toInt();
    if (!ui->leSmoke->text().isEmpty())    jsonObj["smoke"]       = ui->leSmoke->text().toInt();

    // 3. 发送
    sendJsonData(jsonObj);
}

void MainWindow::onSendNetwork()
{
    //json字符串 和  json对象
    QJsonObject jsonObj;
    jsonObj["configtype"] = 2; // 2 是网络配置
    jsonObj["backend_server"] = ui->leBackendServer->text();
    jsonObj["mqtt_server"] = ui->leMqttServer->text();
    jsonObj["wifi_username"] = ui->leWifiUser->text();
    jsonObj["wifi_ssid"] = ui->leWifiSsid->text();

    sendJsonData(jsonObj);
}

void MainWindow::sendJsonData(const QJsonObject &jsonObj)
{
    if (!serial->isOpen()) {
        QMessageBox::warning(this, "警告", "请先打开串口！");
        return;
    }

    QJsonDocument doc(jsonObj);
    // 将 JSON 转换为紧凑格式的字节数组，并添加换行符方便单片机解析
    QByteArray data = doc.toJson(QJsonDocument::Compact) + "\r\n";

    serial->write(data);

    // 在调试窗口显示发送的数据
    ui->teDebug->append("发送数据: " + QString(data));
}