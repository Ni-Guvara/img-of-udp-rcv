#include "picture.h"
#include "ui_picture.h"

#include "./control/qswitchbutton.h"
#include "./utils/udpdatarcv.h"

#include <QNetworkDatagram>

Picture::Picture(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Picture),
    isListen_(false)
{
    ui->setupUi(this);

    ui->protocolCB->addItem("TCP");
    ui->protocolCB->addItem("UDP");
    ui->IpLE->setText("192.168.1.10");
    ui->portLE->setText("1234");

    updDataRcv_ = new UdpDataRcv();
    udpSocket_ = new QUdpSocket();

    connect(ui->protocolCB, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Picture::onComBoxIndecChanged);// 切换协议
    connect(ui->listenPB, &QPushButton::clicked, this, &Picture::onListenStart);
    connect(ui->retSettingsPB, &QPushButton::clicked, [&](){ emit retSettings();});
}

Picture::~Picture()
{
    delete ui;
}

void Picture::onComBoxIndecChanged(int index)
{
    if(index == 1)
    {
        qDebug() << "UDP" << "index" <<index ;
        ui->IpLE->setEnabled(false);
    }else {

        qDebug() << "TCP" << "index" <<index ;
        ui->IpLE->setEnabled(true);
    }
}

void Picture::onListenStart()
{
    if(!isListen_)
    {
        if(ui->protocolCB->currentIndex() == 1)
        {
            unsigned short  port = static_cast<unsigned short>(ui->portLE->text().toShort());
            updDataRcv_->start(port);
            sendInstruct(); // 向板子发送开始指令
        }else {

            qDebug() << "TCP";
        }
        ui->protocolCB->setEnabled(false);
        ui->listenPB->setText("关闭监听");
    }else {

        if(ui->protocolCB->currentIndex() == 1)
        {
            sendInstruct(); // 向板子发送停止指令
        }else {

        }

        ui->protocolCB->setEnabled(true);
        ui->listenPB->setText("开启监听");
        updDataRcv_->stop();
    }
    isListen_ = !isListen_;
}

void Picture::sendInstruct()
{
    QByteArray send_data;
    send_data.append(static_cast<char>(!isListen_));

    QString addressText = "192.168.10.1";
    const QHostAddress address = QHostAddress(addressText);
    const unsigned short port = 1234;
    qint64 ret = udpSocket_->writeDatagram(QNetworkDatagram(send_data,address,port));
    qDebug()<<"向板子发送的指令 ：" << send_data ;

    if(ret < 0)
    {
        qDebug() << "发送失败";
    }
}
