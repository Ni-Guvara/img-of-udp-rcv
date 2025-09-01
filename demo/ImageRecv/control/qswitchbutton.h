#ifndef QSWITCHBUTTON_H
#define QSWITCHBUTTON_H

#include <QPushButton>

class QVariantAnimation;

class QSwitchButton : public QPushButton
{ 
    Q_OBJECT
public:
    explicit QSwitchButton(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *);

private:
    void onToggled(bool checked);
private:
    qreal progress = 0;
    QVariantAnimation *animation = nullptr;
};

#endif // QSWITCHBUTTON_H

