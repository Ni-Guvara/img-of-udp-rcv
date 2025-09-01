#ifndef TASKPROCESSOR_H
#define TASKPROCESSOR_H

#include <QObject>
#include <QThreadPool>
#include <imagebuffer.h>
#include <udpimgsavethread.h>
#include <threadpool.h>

using namespace std;
using namespace placeholders;

class TaskProcessor : public QObject
{
    Q_OBJECT
private:
    ImageBuffer *imgBuf;
    ThreadPool pool_;

public:
    TaskProcessor();
    TaskProcessor(ImageBuffer *data);
    ~TaskProcessor();

public slots:
    void processData()
    {
        pool_.submitTask(std::bind(&SubMitTask::save, imgBuf));

        // QThreadPool::globalInstance()->start(new Task(imgBuf)); // 创建图像保存任务并提交给全局线程池
    }
};

#endif // TASKPROCESSOR_H
