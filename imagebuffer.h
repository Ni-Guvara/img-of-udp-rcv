#ifndef IMAGEBUFFER_H
#define IMAGEBUFFER_H

#include <QDateTime>
#include <QQueue>
#include <QImage>
#include <QMutex>
#include <QDir>

#include <QDebug>

#define IMAGELENGTHDBUDP 3407872

class ImageBuffer : public QObject
{
    Q_OBJECT
public:
    ImageBuffer();
    ImageBuffer(const ImageBuffer &);
    ImageBuffer &operator=(const ImageBuffer &);
    ~ImageBuffer();

    void appendImageData(QByteArray &img);
    void saveImageData();
    void clearBuffer();

    int len();
    bool isEmpty();

private:
    std::mutex mtx_;

    QQueue<QByteArray> imgs;

    int imgLen;

    // 图像保存
    bool parseImage(QByteArray img);
    bool saveImgAndInfo(QImage img);

    bool saveImageOfFrame(QByteArray imgStream);

signals:
    void imgDataArrived();
    void sdSavRcd(QString rcd);
};

#endif // IMAGEBUFFER_H
