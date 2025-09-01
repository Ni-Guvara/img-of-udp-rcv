#include "udpreceiverthread.h"


UdpReceiverThread::UdpReceiverThread(QObject *parent, ImageBuffer * buf)
    : QThread(parent),
      udpSocket(new QUdpSocket(this)),
      port(1234) // 示例端口，根据你的需要更改
{
    init(buf);
}

UdpReceiverThread::~UdpReceiverThread()
{
    closesocket(winRecvSocket);
}

void UdpReceiverThread::startThread()
{
    s_thdsts = true;
    this->start();
}

void UdpReceiverThread::stopThread()
{
    s_thdsts = false;
    this->udpImg.clear();
}

void UdpReceiverThread::clearUdpImg()
{
    this->udpImg.clear();
    this->imgBuf->clearBuffer();
}

void UdpReceiverThread::run()
{
    while(s_thdsts)
    {
        net_pack_size = recvfrom(winRecvSocket, buffer, 65535, 0, (struct sockaddr *)&winSendSockAddr, &winSendSockAddrLen);    // 接收发送的数据包
        QByteArray hd(4, Qt::Uninitialized);
        memcpy(hd.data(), buffer, 4);

        if(hd == QByteArray::fromHex("f05aa50f"))
        {
            if(cnt >= IMGPACKAGENUM)
            {
               if(udpImg.size() >= IMAGELENGTHDBUDP)
               {
                    imgBuf->appendImageData(udpImg);
               }
            }
            udpImg.clear();
            cnt = 0;
        }

        if(net_pack_size > 0)        {
            cnt++;
            udpImg.append(buffer, static_cast<int>(net_pack_size));
        }
    }
}

void UdpReceiverThread::init(ImageBuffer * buf)
{
    imgBuf = buf;                                                                        // 引入的bmp文件缓存

    int ret = -1;
    int result;
    int buffer_size = 8 * 1024 * 1024 ;                                                  // 设置套接字接收缓冲区大小

    WSADATA wsaData;                                                                     // winsock 环境初始化
    WSAStartup(MAKEWORD(2,2), & wsaData);
    memset(&winSendSockAddr, 0, sizeof(winSendSockAddr));                                // 初始化winSendSockAddr
    winSendSockAddrLen = sizeof(winSendSockAddr);
    winRecvSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    winRecvSockAddr.sin_family = AF_INET;                                                // 初始化监听地址、端口
    winRecvSockAddr.sin_port   = htons(PORT);
    winRecvSockAddr.sin_addr.S_un.S_addr = htonl(INADDR_ANY);
    ret = bind(winRecvSocket, (SOCKADDR*)&winRecvSockAddr, sizeof(winRecvSockAddr));     // port(1234)端口绑定
    result = setsockopt(winRecvSocket, SOL_SOCKET, SO_RCVBUF, (const char*)(&buffer_size), sizeof(buffer_size));

    buffer = (char *)malloc(sizeof(char)  * 65535);                                      // 为应用缓存分配内存空间
}


