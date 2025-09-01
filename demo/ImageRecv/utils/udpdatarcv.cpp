#include "udpdatarcv.h"

int Thread::createdId_ = 0;

Thread::Thread(): id_(createdId_++){

}

Thread::Thread(Thread::Func f) : id_(createdId_++)
{
    f_ = f;
}

void Thread::setFunc(Thread::Func f)
{
    f_ = f;
}

void Thread::start()
{
    std::thread t(f_, id_);   // 将线程函数放入到先线程中
    t.detach();
}

UdpDataRcv::UdpDataRcv() :
    port_(PORT),
    isRunning_(true),
    currentSaveThreadSize_(5),
    currentImgsSize_(0),
    imgNum_(0)

{

}

UdpDataRcv::~UdpDataRcv()
{
    isRunning_ = false;
    std::unique_lock<std::mutex> lock(imgsQueMtx_);
    imgsQueNotEmpty_.notify_all();
    conExit_.wait(lock, [&]()->bool{  return saveThreadsMap_.size() == 0;});
}



void UdpDataRcv::init(u_short port)
{
    int ret = -1;
    int buffer_size = 4 * 1024 * 1024 ;                                                  // 接收缓冲区大小

    port_ = port;
    isRunning_ = true ;
    currentSaveThreadSize_ = 5;
    currentImgsSize_ = 0;
    imgNum_ = 0;

#ifdef WIN32
    WSADATA wsaData;                                                                     // winsock 环境初始化
    WSAStartup(MAKEWORD(2,2), &wsaData);
    memset(&sendSockAddr_, 0, sizeof(sendSockAddr_));                                    // 初始化winSendSockAddr
    sendSockAddrSize_ = sizeof(sendSockAddr_);
    socket_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    recvSockAddr_.sin_family = AF_INET;                                                  // 初始化监听地址、端口
    recvSockAddr_.sin_port   = htons(port_);
    recvSockAddr_.sin_addr.S_un.S_addr = htonl(INADDR_ANY);
    ret = bind(socket_, (SOCKADDR*)&recvSockAddr_, sizeof(recvSockAddr_));               // port(1234)端口绑定
    setsockopt(socket_, SOL_SOCKET, SO_RCVBUF, (const char*)(&buffer_size), sizeof(buffer_size));

    // 设置阻塞超时，错误返回码 10060
    struct timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;
    setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

#else
    {
        //创建socket网络文件
        socket_ = socket(AF_INET,SOCK_DGRAM,0);//ipv4协议，数据报式套接（UDP）,套接字协议（0：默认协议）
        if(socket_ < 0)
        {
            qDebug()<<"socket";
            return ;
        }
        //创建套接字结构体-填入ip及port
        struct sockaddr_in local;
        memset(&local, 0, sizeof(local));//初始化结构体
        local.sin_family = AF_INET;//通信协议-ipv4
        local.sin_port = htons(PORT);//使用命令行参数+网络字节序转化接口
        local.sin_addr.s_addr = htonl(INADDR_ANY);
        //将网络文件与套接字进行绑定（强相关）
        if(bind(socket_,(struct sockaddr*)&local,sizeof(local))==-1)
        {
            qDebug()<<"bind";
            return ;
        }
        setsockopt(socket_, SOL_SOCKET, SO_RCVBUF, (const char*)(&buffer_size), sizeof(buffer_size));

        // 设置阻塞超时，错误返回码 10060
        struct timeval timeout;
        timeout.tv_sec = 2;
        timeout.tv_usec = 0;
        setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));
    }

#endif

    recvBuf_ = (char *)malloc(sizeof(char)  * 1024);                                      // 为应用缓存分配内存空间

}

void UdpDataRcv::start(u_short port)
{

    init(port);   // 初始化成员变量


    if(!udpDataRecvThread_)  // 接收线程
        udpDataRecvThread_ = std::unique_ptr<Thread>(new Thread(std::bind(&UdpDataRcv::recvDatagramHandler,this, std::placeholders::_1)));
    udpDataRecvThread_->start();

    for(int i = 0; i < currentSaveThreadSize_; i++)  // 创建保存线程
    {
        auto f  = std::bind(&UdpDataRcv::saveImageHandler,this, std::placeholders::_1);
        std::unique_ptr<Thread> ptr = std::make_unique<Thread>(f);
        saveThreadsMap_.emplace(ptr->getId(), std::move(ptr));
    }

    for(const auto &pair : saveThreadsMap_)   // 启动线程
    {
        pair.second->start();
    }
}

void UdpDataRcv::stop()
{
    isRunning_ = false;
    std::unique_lock<std::mutex> lock(imgsQueMtx_);
    imgsQueNotEmpty_.notify_all();
    conExit_.wait(lock, [&]()->bool{  return saveThreadsMap_.size() == 0;});
    qDebug() << "正在关闭UDP监听";
}

void UdpDataRcv::recvDatagramHandler(int threadId)
{
    qDebug() <<"Thread id :" << threadId << "正在接收UDP Packets";

    int   cnt_ = 0;
    int   netPackSize_ = -1;
    while(isRunning_)
    {
        {

            netPackSize_ = recvfrom(socket_, recvBuf_, 1024, 0, (struct sockaddr *)&sendSockAddr_, &sendSockAddrSize_);    // 接收发送的数据包
            if(netPackSize_ == BLOCK_ERROR_CODE)
                continue;

            QByteArray hd(4, Qt::Uninitialized);
            memcpy(hd.data(), recvBuf_, 4);

            if(hd == QByteArray::fromHex(QByteArray::fromStdString(FRAMEHEAD)))
            {
                if(cnt_ >= IMGPACKAGENUM)
                {
                    qDebug() <<"cnt_ ： " << cnt_ ;
                    if(udpImg_.size() >= IMAGELENGTHDBUDP)
                    {
                        {
                            std::unique_lock<std::mutex> lock(imgsQueMtx_);
                            qDebug() << "size_" << IMAGELENGTHDBUDP;
                            imgsQue_.emplace(udpImg_);
                            currentImgsSize_++;
                            imgsQueNotFull_.wait(lock, [&]()->bool{
                                                     return currentImgsSize_ < MAX_IMG_SIZE;
                                                 });
                            imgsQueNotEmpty_.notify_all();
                        }
                    }
                }
                udpImg_.clear();
                cnt_ = 0;
            }

            if(netPackSize_ > 0)        {
                cnt_++;
                udpImg_.append(recvBuf_, static_cast<int>(netPackSize_));
            }
        }
    }
}

void UdpDataRcv::saveImageHandler(int threadId)
{
    qDebug() << "Thread id : " << threadId << "正在保存图像";
    for(;;)
    {
        QByteArray pop_img;
        {
            std::unique_lock<std::mutex> lock(imgsQueMtx_);
            //            imgsQueNotEmpty_.wait(lock, [&]()->bool{return currentImgsSize_ > 0;});
            while(currentImgsSize_ == 0)
            {
                if(!isRunning_)  // 线程退出
                {
                    saveThreadsMap_.erase(threadId);    // 依据threadId 清除掉unordered_map的线程
                    conExit_.notify_all();
                    return;
                }

                imgsQueNotEmpty_.wait(lock);
            }
            qDebug () << "Thread id : " << threadId << " save";
            pop_img = imgsQue_.front();
            imgsQue_.pop();
            currentImgsSize_--;

            if(currentImgsSize_ > 0)
                imgsQueNotEmpty_.notify_all();

            imgsQueNotFull_.notify_all();
        }

        QByteArray frameHead = pop_img.mid(0, 4);                 // 取帧头进行比较
        if(frameHead == QByteArray::fromHex(FRAMEHEAD))           // 检验帧头
        {
            saveImagesHasFrame(pop_img);                          // 保存有帧头的数据
        }else {
            saveImagesNoFrame(pop_img);                           // 保存没有帧头的数据
        }

    }
}

bool UdpDataRcv::saveImages(QByteArray img)
{
    const int width = 2048;                                 // 图像宽度
    const int height = 416;                                 // 图像高度

    QByteArray temp = img.mid(0, 4);

    int dataIndex = 0;

    QImage image(width, height, QImage::Format_RGB888);
    unsigned char * data = image.bits();

    // 解析字节流
    for(int y = 0 ; y < height ; y++){

        int begin = y * width * 3;

        for(int x = 0 ;x < width * 3 ; x += 3){

            uchar b = static_cast<uchar>(img[dataIndex + 1]);
            uchar g = static_cast<uchar>(img[dataIndex + 2]);
            uchar r = static_cast<uchar>(img[dataIndex + 3]);

            data[begin + x]     = b;
            data[begin + x + 1] = g;
            data[begin + x + 2] = r;
            dataIndex += 4;
        }
    }

    // bmp格式文件的保存
    QString savePath = QDir::currentPath() + "/img";

    QDir dir(savePath);
    if(!dir.exists())
    {
        dir.mkdir(savePath);
    }

    QString nowTime = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
    QString fileName = savePath + "/udp_img_"+ nowTime +"_"+ QString::number(imgNum_) +  ".bmp";
    imgNum_ += 1;

    if (!img.isNull()) {
        if (image.save(fileName))
        {
            QString rcd = "[Record] Image saved to" + fileName;

            qDebug() << "Image saved to" << fileName;
            return true;
        }
        else
        {
            qDebug() << "Failed to save image to" << fileName;
            return false;
        }
    } else {
        qDebug() << "No image data available to save.";
        return false;
    }
}

void UdpDataRcv::saveImagesHasFrame(QByteArray img)
{
    int len = img.size();
    QByteArray noFrmImg =img.mid(4,len - 4);
    saveImages(noFrmImg);
}

void UdpDataRcv::saveImagesNoFrame(QByteArray img)
{
    saveImages(img);
}


