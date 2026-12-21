#include "imagethreshold.h"

#include <QDial>
#include <QHBoxLayout>
#include <QLabel>
#include <QLCDNumber>
#include <QPixmap>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QtGlobal>

ImageThreshold::ImageThreshold(QWidget *parent)
    : QWidget(parent, Qt::Window)
{
    setWindowTitle(QStringLiteral("影像閥值處理"));
    resize(720, 480);

    thumbLabel = new QLabel(this);
    thumbLabel->setFixedSize(140, 140);
    thumbLabel->setAlignment(Qt::AlignCenter);
    thumbLabel->setFrameShape(QFrame::StyledPanel);

    lcdNumber = new QLCDNumber(3, this);
    lcdNumber->setSegmentStyle(QLCDNumber::Flat);
    lcdNumber->setFixedHeight(40);

    thresholdDial = new QDial(this);
    thresholdDial->setRange(0, 255);
    thresholdDial->setNotchesVisible(true);
    thresholdDial->setFixedSize(140, 140);

    auto *leftLayout = new QVBoxLayout();
    leftLayout->addWidget(thumbLabel, 0, Qt::AlignHCenter);
    leftLayout->addWidget(lcdNumber);
    leftLayout->addWidget(thresholdDial, 0, Qt::AlignHCenter);
    leftLayout->addStretch();

    previewScroll = new QScrollArea(this);
    previewScroll->setAlignment(Qt::AlignCenter);
    previewLabel = new QLabel(previewScroll);
    previewLabel->setAlignment(Qt::AlignCenter);
    previewScroll->setWidget(previewLabel);

    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->addLayout(leftLayout);
    mainLayout->addWidget(previewScroll, 1);

    connect(thresholdDial, &QDial::valueChanged, this, &ImageThreshold::onThresholdChanged);
}

void ImageThreshold::setSourceImage(const QImage &img, int initialThreshold)
{
    if (img.isNull())
        return;

    grayImg = img.convertToFormat(QImage::Format_Grayscale8);

    QPixmap thumb = QPixmap::fromImage(img).scaled(
        thumbLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    thumbLabel->setPixmap(thumb);

    int clamped = qBound(0, initialThreshold, 255);
    thresholdDial->blockSignals(true);
    thresholdDial->setValue(clamped);
    thresholdDial->blockSignals(false);

    lcdNumber->display(clamped);
    updateBinaryPreview(clamped);
}

void ImageThreshold::onThresholdChanged(int value)
{
    lcdNumber->display(value);
    updateBinaryPreview(value);
}

void ImageThreshold::updateBinaryPreview(int threshold)
{
    if (grayImg.isNull())
        return;

    const int w = grayImg.width();
    const int h = grayImg.height();
    QImage binaryImg(w, h, QImage::Format_Grayscale8);

    for (int y = 0; y < h; ++y) {
        const uchar *srcLine = grayImg.constScanLine(y);
        uchar *dstLine = binaryImg.scanLine(y);
        for (int x = 0; x < w; ++x) {
            dstLine[x] = (srcLine[x] >= threshold) ? 255 : 0;
        }
    }

    QPixmap pm = QPixmap::fromImage(binaryImg);
    previewLabel->setPixmap(pm);
    previewLabel->resize(pm.size());
}