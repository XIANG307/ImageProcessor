#ifndef IMAGETHRESHOLD_H
#define IMAGETHRESHOLD_H

#include <QImage>
#include <QWidget>

class QDial;
class QLabel;
class QLCDNumber;
class QScrollArea;

class ImageThreshold : public QWidget
{
    Q_OBJECT

public:
    explicit ImageThreshold(QWidget *parent = nullptr);
    ~ImageThreshold() override = default;

    void setSourceImage(const QImage &img, int initialThreshold = 128);

private slots:
    void onThresholdChanged(int value);

private:
    void updateBinaryPreview(int threshold);

    QImage grayImg;

    QLabel *thumbLabel = nullptr;
    QLCDNumber *lcdNumber = nullptr;
    QDial *thresholdDial = nullptr;
    QScrollArea *previewScroll = nullptr;
    QLabel *previewLabel = nullptr;
};

#endif // IMAGETHRESHOLD_H