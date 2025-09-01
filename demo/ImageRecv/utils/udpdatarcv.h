#ifndef UDPDATARCV_H
#define UDPDATARCV_H

#include <vector>
#include <queue>
#include <mutex>
#include <thread>
#include <functional>
#include <unordered_map>
#include <condition_variable>
#include <memory>

#if 0
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#endif

#include <QDir>
#include <QImage>
#include <QDateTime>
#include <QDebug>

#ifdef WIN32
#include <winsock2.h>
#endif

#define IMAGELENGTHDBUDP              3407872
#define IMGPACKAGENUM                 3328

#define PORT                          1234
#define MAX_IMG_SIZE                  1024
#define BLOCK_ERROR_CODE              10060
#define FRAMEHEAD                     "f05aa50f"

class Thread
{

public:
    using Func = std::function<void(int)>;

    Thread();
    Thread(Func f);
    ~Thread() = default;

    void setFunc(Func f);
    void start();                     // 启动线程
    inline int getId(){
        return id_;
    }

private:
    Func  f_;
    int   id_;

    static int createdId_;

};


class UdpDataRcv
{
public:
    UdpDataRcv();
    ~UdpDataRcv();

    void start(u_short port);
    void stop();


private:
    u_short                                           port_;
    QByteArray                                        udpImg_;
    QByteArray                                        datagram_;
#if WIN32
    SOCKET                                            socket_;             // win网络编程
    SOCKADDR_IN                                       recvSockAddr_;
    SOCKADDR_IN                                       sendSockAddr_;
    int                                               sendSockAddrSize_;
#else
    int                                               socket_;
    struct sockaddr_in                                recvSockAddr_;
    struct sockaddr_in                                sendSockAddr_;
    socklen_t                                         sendSockAddrSize_;
#endif

    bool                                              isRunning_;
    std::unordered_map<int, std::unique_ptr<Thread>>  saveThreadsMap_;  // 保存功能的线程
    int                                               currentSaveThreadSize_;

    std::unique_ptr<Thread>                           udpDataRecvThread_;

    std::queue<QByteArray>                            imgsQue_;         // 图像队列
    int                                               currentImgsSize_;
    int                                               imgNum_;
    char*                                             recvBuf_;

    std::mutex                                        imgsQueMtx_;
    std::condition_variable                           imgsQueNotEmpty_;
    std::condition_variable                           imgsQueNotFull_;
    std::condition_variable                           conExit_;

    void init(u_short port);

    void recvDatagramHandler(int threadId);   // 进行数据报处理的线程函数
    void saveImageHandler(int threadId);      // 进行图像的保存的线程函数


    bool saveImages(QByteArray img);                        // 进行图像保存
    void saveImagesHasFrame(QByteArray img);
    void saveImagesNoFrame(QByteArray img);
};

#endif // UDPDATARCV_H
