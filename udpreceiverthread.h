#ifndef UDPRECEIVERTHREAD_H
#define UDPRECEIVERTHREAD_H

#include <QNetworkDatagram>
#include <QUdpSocket>
#include <QByteArray>
#include <QThread>
#include <QMutex>

#include <imagebuffer.h>
#include <winsock2.h>


#define IMAGELENGTHDBUDP              3407872
#define IMGPACKAGENUM                 3328

#define PORT                          1234

class UdpReceiverThread : public QThread
{
    Q_OBJECT

public:
    UdpReceiverThread(QObject *parent = nullptr, ImageBuffer * buf = nullptr);
    ~UdpReceiverThread()override;

    void startThread();     // 启动线程
    void stopThread();      // 关闭线程
    void clearUdpImg();     // 清空容器

public slots:
    void stop() {
        s_thdsts = true;
    }

signals:
    void newDataReceived();

protected:
    void run() override;

private:
    QUdpSocket     *udpSocket;
    quint16        port;                  // 你想要监听的端口
    ImageBuffer    *imgBuf;
    QByteArray     udpImg;
    QByteArray     datagram;
    SOCKET         winRecvSocket;         // win网络编程
    SOCKADDR_IN    winRecvSockAddr;
    SOCKADDR_IN    winSendSockAddr;
    int            winSendSockAddrLen;
    int            net_pack_size;
    char           *buffer;
    bool           s_thdsts = true;
    int            cnt = 0;

    void init(ImageBuffer * buf);

};

#endif // UDPRECEIVERTHREAD_H
