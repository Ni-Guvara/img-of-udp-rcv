#include "udpimgsavethread.h"


UdpImgSaveThread::UdpImgSaveThread()
{

}

UdpImgSaveThread::UdpImgSaveThread(ImageBuffer* imgBuffer, QMutex* mutex)
{
    this->imgsBuffer = imgBuffer;
    this->mutex      = mutex;
}

void UdpImgSaveThread::run()
{
    while(!this->imgsBuffer->isEmpty())
    {
        this->imgsBuffer->saveImageData(this->mutex);
    }
}
