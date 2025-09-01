#include "client.h"

#include "ui_client.h"

#include <QNetworkDatagram>
#include <QJsonParseError>
#include <QImageReader>
#include <QMessageBox>
#include <QFileDialog>
#include <QDataStream>
#include <QtConcurrent>
#include <QDateTime>
#include <QtEndian>
#include <QFuture>
#include <QPixmap>
#include <QThread>
#include <QFile>
#include <QDir>

#include <algorithm>


Client::Client(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Client), socket(new QTcpSocket(this)), udpSocket(new QUdpSocket(this))
{
    ui->setupUi(this);

    sendIns   =  true;
    isMonitor =  true;
    imgsBuffer = new ImageBuffer();                                                      // 文件缓存

    QStringList hostWordList, portWordList;                                              // 地址和端口自动补全以及默认提示
    hostWordList << tr("192.168.1.10");
    portWordList << tr("1234");
    QCompleter* completerHost = new QCompleter(hostWordList, this);
    QCompleter* completerPort = new QCompleter(portWordList, this);
    ui->host_lineEdit->setCompleter(completerHost);                                      // UI显示
    ui->port_lineEdit->setCompleter(completerPort);
    ui->host_lineEdit->setPlaceholderText(tr("192.168.1.10"));
    ui->port_lineEdit->setPlaceholderText(tr("1234"));
    connect(ui->pBSendIns, &QPushButton::clicked, this, &Client::sendInstruct);          // 发送指令
    connect(ui->pBChsImg, &QPushButton::clicked, this, &Client::selectShow);
    connect(ui->clearButton,&QPushButton::clicked,this,&Client::clearShow);
    connect(ui->pBMonitor, &QPushButton::clicked, this, &Client::startMonitor);
    connect(imgsBuffer, SIGNAL(sdSavRcd(QString)), this, SLOT(savRcdShow(QString)));

    udpReceiverThread = new UdpReceiverThread(this, imgsBuffer);
    tsk_procr = new TaskProcessor(imgsBuffer);
    connect(imgsBuffer, &ImageBuffer::imgDataArrived, tsk_procr, &TaskProcessor::processData);
}

Client::~Client()
{
    udpReceiverThread->terminate();
    delete udpReceiverThread;
    udpReceiverThread = nullptr;
    QThreadPool::globalInstance()->waitForDone();
    delete imgsBuffer;
    delete ui;
}

void Client::sendInstruct()
{
    QByteArray send_data;

    send_data.append(static_cast<char>(sendIns));

    // 目的地址、端口
    const QString address_text = "192.168.1.10";
    const QHostAddress address = QHostAddress(address_text);
    const unsigned short port = 1234;
    qint64 ret = udpSocket->writeDatagram(QNetworkDatagram(send_data,address,port));
    if(-1 == ret)
        qDebug() << "指令发送失败";
    else {
        qDebug() << "指令发送成功---" << sendIns;
        sendIns = !sendIns;
    }

    if(sendIns)
    {
        this->udpReceiverThread->clearUdpImg();
        ui->pBSendIns->setText("发送指令");
    }else {
        ui->pBSendIns->setText("停止指令");
    }
}



void Client::clearShow()
{
    imageData.clear();
    ui->imageLabel->clear();
}

void Client::savRcdShow(QString rcd)
{
    ui->lbRcd->clear();
    ui->lbRcd->setText(rcd);
}

void Client::startMonitor()
{
    if(isMonitor)
    {
        this->udpReceiverThread->startThread();
        ui->pBMonitor->setText("关闭监听");
    }
    else {
        this->udpReceiverThread->stopThread();
        ui->pBMonitor->setText("开启监听");
    }
    isMonitor = !isMonitor;
}

void Client::selectShow()
{
    QString filePath = QFileDialog::getOpenFileName(this, tr("Open Image"), "./", tr("*.bmp;;*.jpg;;*.png"));
    QPixmap pixMap = QPixmap(filePath);

    QSize   scaleSize(1024, 208);                                          // 等比缩小
    QPixmap scalePic = pixMap.scaled(scaleSize, Qt::KeepAspectRatio);

    ui->imageLabel->clear();                                               // 清除label显示的图像
    ui->imageLabel->setPixmap(scalePic);
}


