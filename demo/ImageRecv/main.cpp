#include <QApplication>

#include "./ui/picture.h"


int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    Picture pic;
    pic.show();
    return a.exec();
}
