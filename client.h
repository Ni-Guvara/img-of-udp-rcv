#ifndef CLIENT_H
#define CLIENT_H

#include <QMainWindow>
#include <QThreadPool>
#include <QCompleter>
#include <QUdpSocket>
#include <QTcpSocket>
#include <QDateTime>
#include <QWidget>
#include <QThread>
#include <QMutex>
#include <QImage>
#include <QFile>


#include <thread>
#include <memory>
#include <iostream>
#include <winsock2.h>


#include "udpreceiverthread.h"
#include "taskprocessor.h"


#define IMAGELENGTHDBUDP           3407872




QT_BEGIN_NAMESPACE
namespace Ui { class Client; }
QT_END_NAMESPACE

class Client : public QMainWindow
{

    Q_OBJECT

public:
    Client(QWidget *parent = nullptr);
    ~Client();

public slots:
    void sendInstruct();    // 发送指令
    void selectShow();      // 图像显示
    void clearShow();
    void savRcdShow(QString rcd);
    void startMonitor();

private:
    Ui::Client          *ui;
    QTcpSocket          *socket;
    QUdpSocket          *udpSocket;
    QByteArray          imageData;                      // 接收网口传递的字节流
    QImage              saveImage;
    ImageBuffer         *imgsBuffer;
    UdpReceiverThread   *udpReceiverThread;
    TaskProcessor       *tsk_procr;     // 线程池
    SOCKET              recvSocket;                     // winsock
    int                 cnt = 0;
    qint64              net_pack_size = 0;
    QDateTime           startTime;
    QDateTime           endTime;
    bool                conSend;
    bool                sendIns;
    bool                isMonitor;

    void saveImgAndInfo(QImage img, int size, QByteArray info);
    void parseImage(QByteArray imgStream);

};
#endif // CLIENT_H
