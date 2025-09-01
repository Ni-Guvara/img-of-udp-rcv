#ifndef PICTURE_H
#define PICTURE_H

#include <QUdpSocket>
#include <QWidget>

namespace Ui {
class Picture;
}

class UdpDataRcv;

class Picture : public QWidget
{
    Q_OBJECT

public:
    explicit Picture(QWidget *parent = nullptr);
    ~Picture();
public slots:

    void onComBoxIndecChanged(int index);
    void onListenStart();

signals:
    void retSettings();

private:
    void sendInstruct();

    Ui::Picture *ui;

    QUdpSocket * udpSocket_;
    UdpDataRcv * updDataRcv_;

    bool isListen_;
};

#endif // PICTURE_H
