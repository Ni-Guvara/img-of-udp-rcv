#include "imagebuffer.h"

ImageBuffer::ImageBuffer()
{
    this->imgLen = 0;
}

ImageBuffer::ImageBuffer(const ImageBuffer &rhs) : imgs(rhs.imgs)
{
}

ImageBuffer &ImageBuffer::operator=(const ImageBuffer &rhs)
{
    if (this != &rhs)
        imgs.operator=(rhs.imgs);
    return *this;
}

ImageBuffer::~ImageBuffer()
{
    imgs.clear();
}

void ImageBuffer::appendImageData(QByteArray &img)
{
    {
        std::unique_lock<std::mutex> lck(mtx_);
        imgs.push_back(img);
    }
    emit imgDataArrived();
}

void ImageBuffer::saveImageData()
{
    {
        std::unique_lock<std::mutex> lck(mtx_);
        QByteArray pop_img;
        pop_img = imgs.front();
        imgs.pop_front();
    }

    // 取帧头进行比较 f05aa50f
    QByteArray frameHead = pop_img.mid(0, 4);
    if (frameHead == QByteArray::fromHex("f05aa50f"))
    {
        saveImageOfFrame(pop_img); // 保存有帧头的数据
    }
    else
    {
        parseImage(pop_img); // 保存没有帧头的数据
    }
}

void ImageBuffer::clearBuffer()
{
    this->imgs.clear();
}

bool ImageBuffer::parseImage(QByteArray img)
{
    const int width = 2048; // 图像宽度
    const int height = 416; // 图像高度

    QByteArray temp = img.mid(0, 4);

    int dataIndex = 0;

    QImage image(width, height, QImage::Format_RGB888);
    unsigned char *data = image.bits();

    // 解析字节流
    for (int y = 0; y < height; y++)
    {

        int begin = y * width * 3;

        for (int x = 0; x < width * 3; x += 3)
        {

            uchar b = static_cast<uchar>(img[dataIndex + 1]);
            uchar g = static_cast<uchar>(img[dataIndex + 2]);
            uchar r = static_cast<uchar>(img[dataIndex + 3]);

            data[begin + x] = b;
            data[begin + x + 1] = g;
            data[begin + x + 2] = r;
            dataIndex += 4;
        }
    }
    return saveImgAndInfo(image);
}

bool ImageBuffer::saveImgAndInfo(QImage img) // 图像保存
{
    QString savePath = QDir::currentPath() + "/img";

    QDir dir(savePath);
    if (!dir.exists())
    {
        dir.mkdir(savePath);
    }

    QString nowTime = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
    QString fileName = savePath + "/udp_img_" + nowTime + "_" + QString::number(this->imgLen) + ".bmp";
    this->imgLen += 1;

    if (!img.isNull())
    {
        if (img.save(fileName))
        {
            QString rcd = "[Record] Image saved to" + fileName;
            emit sdSavRcd(rcd);
            qDebug() << "Image saved to" << fileName;
            return true;
        }
        else
        {
            qDebug() << "Failed to save image to" << fileName;
            return false;
        }
    }
    else
    {
        qDebug() << "No image data available to save.";
        return false;
    }
}

bool ImageBuffer::saveImageOfFrame(QByteArray img)
{
    int len = img.size();
    QByteArray noFrmImg = img.mid(4, len - 4);
    return parseImage(noFrmImg);
}

int ImageBuffer::len()
{
    return imgs.length();
}
