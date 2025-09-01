#ifndef UDPIMGSAVETHREAD_H
#define UDPIMGSAVETHREAD_H

#include <QMutex>
#include <QThread>
#include <QRunnable>
#include <imagebuffer.h>

class Task : public QRunnable
{

public:
    Task(ImageBuffer *buf)
    {
        imgBuffer = buf;
    }

private:
    ImageBuffer *imgBuffer;

protected:
    void run() override
    {
        this->imgBuffer->saveImageData();
    }
};

class SubMitTask
{

public:
    Task()
    {
    }

    void save(ImageBuffer *buf)
    {
        buf->saveImageData();
    }
};

class UdpImgSaveThread : public QThread
{
public:
    UdpImgSaveThread();
    UdpImgSaveThread(ImageBuffer *imgBuffer, QMutex *mutex);

private:
    void run() override;

    ImageBuffer *imgsBuffer;
    QMutex *mutex;
};

#endif // UDPIMGSAVETHREAD_H
