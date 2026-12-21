#include "mainwindow.h"
#include "imagethreshold.h"

#include <QAction>
#include <QCloseEvent>
#include <QDebug>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QScrollArea>
#include <QStatusBar>
#include <QStringList>
#include <QStyle>
#include <QToolBar>
#include <QTransform>
#include <QtGlobal>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Image Studio - 影像處理"));
    resize(900, 650);

    setupWorkspace();
    createActions();
    createMenus();
    createToolBars();
    setImageActionsEnabled(false); // T0：未開圖前停用所有影像處理動作

    statusBar()->showMessage(QStringLiteral("Ready | 0 x 0 px"));
}

void MainWindow::setupWorkspace()
{
    scrollArea = new QScrollArea(this);
    scrollArea->setAlignment(Qt::AlignCenter);
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet("QScrollArea { background-color: #222624; border: none; }");

    workspaceLabel = new QLabel(QStringLiteral("IMAGE WORKSPACE"), scrollArea);
    workspaceLabel->setAlignment(Qt::AlignCenter);
    workspaceLabel->setStyleSheet(
        "QLabel {"
        "  background-color: #222624;"
        "  color: #9aa59f;"
        "  font-size: 24px;"
        "  font-weight: bold;"
        "}"
        );
    scrollArea->setWidget(workspaceLabel);
    setCentralWidget(scrollArea);

    // 直方圖／二值化獨立顯示視窗（由主視窗管理並重複使用）
    dstWin = new QLabel(this, Qt::Window);
    dstWin->resize(360, 300);
    dstWin->setAlignment(Qt::AlignCenter);
    dstWin->setScaledContents(true);

    // 水平翻轉預覽視窗（T4 回歸測試用，不改動來源 img）
    flipWin = new QLabel(this, Qt::Window);
    flipWin->resize(360, 280);
    flipWin->setAlignment(Qt::AlignCenter);
    flipWin->setScaledContents(true);

    // 互動式閥值調整視窗
    tWin = new ImageThreshold(this);
}

void MainWindow::createActions()
{
    actionOpen = new QAction(style()->standardIcon(QStyle::SP_DialogOpenButton),
                             QStringLiteral("開啟檔案(&O)"), this);
    actionOpen->setShortcut(QKeySequence::Open);
    actionOpen->setStatusTip(QStringLiteral("開啟本機 PNG / JPG / BMP 影像檔案"));
    connect(actionOpen, &QAction::triggered, this, &MainWindow::onOpenImage);

    actionSave = new QAction(style()->standardIcon(QStyle::SP_DialogSaveButton),
                             QStringLiteral("儲存結果(&S)"), this);
    actionSave->setShortcut(QKeySequence::Save);
    actionSave->setStatusTip(QStringLiteral("儲存目前處理結果或原圖"));
    connect(actionSave, &QAction::triggered, this, &MainWindow::onSaveImage);

    actionExit = new QAction(style()->standardIcon(QStyle::SP_DialogCloseButton),
                             QStringLiteral("結束(&Q)"), this);
    actionExit->setShortcut(QKeySequence::Quit);
    actionExit->setStatusTip(QStringLiteral("結束應用程式"));
    connect(actionExit, &QAction::triggered, this, &QMainWindow::close);

    actionZoomIn = new QAction(QStringLiteral("放大"), this);
    actionZoomIn->setShortcut(QKeySequence::ZoomIn);
    actionZoomIn->setStatusTip(QStringLiteral("放大影像顯示比例（不改動來源像素）"));
    connect(actionZoomIn, &QAction::triggered, this, &MainWindow::onZoomIn);

    actionZoomOut = new QAction(QStringLiteral("縮小"), this);
    actionZoomOut->setShortcut(QKeySequence::ZoomOut);
    actionZoomOut->setStatusTip(QStringLiteral("縮小影像顯示比例（不改動來源像素）"));
    connect(actionZoomOut, &QAction::triggered, this, &MainWindow::onZoomOut);

    actionResetZoom = new QAction(QStringLiteral("重設 100%"), this);
    actionResetZoom->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    actionResetZoom->setStatusTip(QStringLiteral("恢復原始 100% 顯示尺寸"));
    connect(actionResetZoom, &QAction::triggered, this, &MainWindow::onResetZoom);

    actionFlipPreview = new QAction(QStringLiteral("水平翻轉"), this);
    actionFlipPreview->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_G));
    actionFlipPreview->setStatusTip(QStringLiteral("於獨立視窗預覽水平翻轉結果（不改動原圖）"));
    connect(actionFlipPreview, &QAction::triggered, this, &MainWindow::showFlipPreview);

    actionHistogram = new QAction(QStringLiteral("直方圖"), this);
    actionHistogram->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
    actionHistogram->setStatusTip(QStringLiteral("計算並顯示灰階直方圖"));
    connect(actionHistogram, &QAction::triggered, this, &MainWindow::showHistogram);

    actionThreshold = new QAction(QStringLiteral("二值化"), this);
    actionThreshold->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_T));
    actionThreshold->setStatusTip(QStringLiteral("以平均灰階值執行二值化（g >= T）"));
    connect(actionThreshold, &QAction::triggered, this, &MainWindow::showThreshold);

    actionInteractiveThreshold = new QAction(QStringLiteral("閥值化"), this);
    actionInteractiveThreshold->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_I));
    actionInteractiveThreshold->setStatusTip(QStringLiteral("開啟互動式旋鈕調整二值化閥值"));
    connect(actionInteractiveThreshold, &QAction::triggered,
            this, &MainWindow::showInteractiveThreshold);
}

void MainWindow::createMenus()
{
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("檔案(&F)"));
    fileMenu->addAction(actionOpen);
    fileMenu->addAction(actionSave);
    fileMenu->addSeparator();
    fileMenu->addAction(actionExit);

    QMenu *viewMenu = menuBar()->addMenu(QStringLiteral("檢視(&V)"));
    viewMenu->addAction(actionZoomIn);
    viewMenu->addAction(actionZoomOut);
    viewMenu->addAction(actionResetZoom);

    QMenu *imageMenu = menuBar()->addMenu(QStringLiteral("工具(&T)"));
    imageMenu->addAction(actionFlipPreview);
    imageMenu->addAction(actionHistogram);
    imageMenu->addAction(actionThreshold);
    imageMenu->addAction(actionInteractiveThreshold);
}

void MainWindow::createToolBars()
{
    QToolBar *mainToolBar = addToolBar(QStringLiteral("Main ToolBar"));
    mainToolBar->setMovable(false);
    mainToolBar->addAction(actionOpen);
    mainToolBar->addAction(actionSave);
    mainToolBar->addSeparator();
    mainToolBar->addAction(actionZoomIn);
    mainToolBar->addAction(actionZoomOut);
    mainToolBar->addAction(actionResetZoom);
    mainToolBar->addSeparator();
    mainToolBar->addAction(actionFlipPreview);
    mainToolBar->addAction(actionHistogram);
    mainToolBar->addAction(actionThreshold);
    mainToolBar->addAction(actionInteractiveThreshold);
}

void MainWindow::setImageActionsEnabled(bool enabled)
{
    actionSave->setEnabled(enabled);
    actionZoomIn->setEnabled(enabled);
    actionZoomOut->setEnabled(enabled);
    actionResetZoom->setEnabled(enabled);
    actionFlipPreview->setEnabled(enabled);
    actionHistogram->setEnabled(enabled);
    actionThreshold->setEnabled(enabled);
    actionInteractiveThreshold->setEnabled(enabled);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (dstWin)
        dstWin->close();
    if (flipWin)
        flipWin->close();
    if (tWin)
        tWin->close();
    QMainWindow::closeEvent(event);
}

void MainWindow::onOpenImage()
{
    const QString fileName = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("開啟影像"),
        QStringLiteral("."),
        QStringLiteral("影像檔案 (*.png *.jpg *.jpeg *.bmp);;PNG (*.png);;JPEG (*.jpg *.jpeg);;BMP (*.bmp);;所有檔案 (*.*)"));

    if (fileName.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("已取消開啟檔案"), 2500);
        return;
    }

    loadFile(fileName);
}

bool MainWindow::loadFile(const QString &fileName)
{
    qDebug() << "Opening file:" << fileName;

    QImage tempImg;
    if (!tempImg.load(fileName)) {
        QMessageBox::warning(
            this,
            QStringLiteral("開啟失敗"),
            QStringLiteral("無法載入檔案，請確認是否為有效的 PNG / JPG / BMP 影像：\n%1").arg(fileName));
        statusBar()->showMessage(QStringLiteral("影像載入失敗（保留目前畫面）"), 4000);
        return false;
    }

    img = tempImg;
    currentFilePath = fileName;
    zoomFactor = 1.0;

    scrollArea->setWidgetResizable(false);
    workspaceLabel->setStyleSheet("QLabel { background-color: #222624; }");
    setImageActionsEnabled(true);
    updateDisplay();

    if (tWin->isVisible()) {
        calcHist(&img, mtx);
        tWin->setSourceImage(img, getThreshold(mtx));
    }
    return true;
}

void MainWindow::updateDisplay()
{
    if (img.isNull())
        return;

    const QSize scaledSize = img.size() * zoomFactor;
    QPixmap pm = QPixmap::fromImage(img).scaled(
        scaledSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    workspaceLabel->setPixmap(pm);
    workspaceLabel->resize(pm.size());

    const QString baseName = QFileInfo(currentFilePath).fileName();
    statusBar()->showMessage(
        QStringLiteral("%1 | %2 x %3 px | 縮放: %4%")
            .arg(baseName)
            .arg(img.width())
            .arg(img.height())
            .arg(qRound(zoomFactor * 100.0)));
}

void MainWindow::onSaveImage()
{
    if (img.isNull() && dstImg.isNull())
        return;

    const QImage &target = (!dstImg.isNull() && dstWin->isVisible()) ? dstImg : img;

    const QString savePath = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("儲存影像"),
        QStringLiteral("output.png"),
        QStringLiteral("PNG (*.png);;BMP (*.bmp);;JPEG (*.jpg)"));

    if (savePath.isEmpty())
        return;

    if (!target.save(savePath)) {
        QMessageBox::warning(this, QStringLiteral("儲存失敗"),
                             QStringLiteral("無法寫入檔案：%1").arg(savePath));
        return;
    }

    statusBar()->showMessage(QStringLiteral("已儲存至：%1").arg(savePath), 3000);
}

void MainWindow::onZoomIn()
{
    if (img.isNull())
        return;
    zoomFactor = std::min(zoomFactor * 1.25, 5.0);
    updateDisplay();
}

void MainWindow::onZoomOut()
{
    if (img.isNull())
        return;
    zoomFactor = std::max(zoomFactor * 0.8, 0.2);
    updateDisplay();
}

void MainWindow::onResetZoom()
{
    if (img.isNull())
        return;
    zoomFactor = 1.0;
    updateDisplay();
}

void MainWindow::showFlipPreview()
{
    if (img.isNull())
        return;

    // 使用 QTransform 水平翻轉至新影像，不改動主視窗來源 img（T4）
    const QImage flipped = img.transformed(QTransform().scale(-1.0, 1.0));

    // 小圖（如 3x2 測試圖）印出像素灰階矩陣方便驗證 T4
    if (flipped.width() * flipped.height() <= 32) {
        qDebug() << "=== Horizontal Flip Preview Pixels ===";
        for (int y = 0; y < flipped.height(); ++y) {
            QStringList rowVals;
            for (int x = 0; x < flipped.width(); ++x) {
                rowVals << QString::number(qGray(flipped.pixel(x, y)));
            }
            qDebug().noquote() << QStringLiteral("Row %1: %2").arg(y).arg(rowVals.join(", "));
        }
    }

    flipWin->setWindowTitle(QStringLiteral("幾何轉換預覽（水平翻轉）"));
    flipWin->resize(flipped.size().expandedTo(QSize(240, 180)).boundedTo(QSize(720, 540)));
    flipWin->setPixmap(QPixmap::fromImage(flipped));
    flipWin->show();
    flipWin->raise();
    flipWin->activateWindow();
}

void MainWindow::calcHist(const QImage *srcImg, unsigned int *hisMtx)
{
    // 每次呼叫先歸零 256 個 bin，避免換圖或重複點擊時殘留舊計數（T2）
    std::fill(hisMtx, hisMtx + hisSize, 0U);

    for (int j = 0; j < srcImg->height(); ++j) {
        for (int i = 0; i < srcImg->width(); ++i) {
            const int gray = qGray(srcImg->pixel(i, j));
            ++hisMtx[gray];
        }
    }
}

void MainWindow::drawHistogram(const unsigned int *hisMtx, QImage *rsltImg)
{
    // 加入四周留白讓端點柱（0 與 255）及基線清楚落在有效區內
    constexpr int margin = 12;
    constexpr int plotW = W;
    constexpr int plotH = H;
    const int canvasW = plotW + margin * 2;
    const int canvasH = plotH + margin * 2;
    const int baseline = margin + plotH - 1;

    *rsltImg = QImage(QSize(canvasW, canvasH), QImage::Format_RGB32);
    rsltImg->fill(Qt::white);

    unsigned int maxCount = 0;
    for (int i = 0; i < hisSize; ++i) {
        if (hisMtx[i] > maxCount)
            maxCount = hisMtx[i];
    }
    if (maxCount == 0)
        return;

    QPainter painter(rsltImg);

    // 繪製底線（基線）
    painter.setPen(QColor(180, 180, 180));
    painter.drawLine(margin, baseline, margin + plotW - 1, baseline);

    // 由基線向上畫柱，跳過空 bin 並以浮點數四捨五入計算柱高
    painter.setPen(Qt::black);
    for (int i = 0; i < hisSize; ++i) {
        if (hisMtx[i] == 0)
            continue;

        const int barHeight = qRound(
            static_cast<double>(plotH - 1) * static_cast<double>(hisMtx[i]) / static_cast<double>(maxCount));
        const int yTop = baseline - barHeight;
        painter.drawLine(margin + i, baseline, margin + i, yTop);
    }
    painter.end();
}

int MainWindow::getThreshold(const unsigned int *hisMtx)
{
    const quint64 totalPixels = static_cast<quint64>(img.width()) * img.height();
    if (totalPixels == 0)
        return 128;

    quint64 sum = 0;
    for (int i = 0; i < hisSize; ++i) {
        sum += static_cast<quint64>(i) * hisMtx[i];
    }
    return static_cast<int>(sum / totalPixels);
}

void MainWindow::getBinaryImage(const QImage *srcImg, QImage *rsltImg, int TH)
{
    // 依教材第 16 頁延伸挑戰定義：g >= T 輸出 255（白），否則 0（黑）
    *rsltImg = QImage(srcImg->size(), QImage::Format_Grayscale8);
    qDebug() << "Binary Threshold (g >= T) =" << TH;

    for (int j = 0; j < srcImg->height(); ++j) {
        for (int i = 0; i < srcImg->width(); ++i) {
            const int outVal = (qGray(srcImg->pixel(i, j)) >= TH) ? 255 : 0;
            rsltImg->setPixel(i, j, qRgb(outVal, outVal, outVal));
        }
    }
}

void MainWindow::showHistogram()
{
    if (img.isNull())
        return;

    calcHist(&img, mtx);
    drawHistogram(mtx, &dstImg);

    // 統計並輸出非零 bin 與總和（方便 T1–T3 檢核佐證）
    quint64 total = 0;
    QStringList nonZeroBins;
    for (int i = 0; i < hisSize; ++i) {
        total += mtx[i];
        if (mtx[i] > 0 && nonZeroBins.size() < 16) {
            nonZeroBins << QStringLiteral("H[%1]=%2").arg(i).arg(mtx[i]);
        }
    }
    const QString summary = QStringLiteral("總像素=%1 | 非零: %2%3")
                                .arg(total)
                                .arg(nonZeroBins.join(", "))
                                .arg(nonZeroBins.size() >= 16 ? QStringLiteral(" ...") : QString());
    qDebug().noquote() << "[Histogram]" << summary;
    statusBar()->showMessage(summary, 5000);

    dstWin->setWindowTitle(QStringLiteral("直方圖 (總像素 = %1)").arg(total));
    dstWin->resize(360, 300);
    dstWin->setPixmap(QPixmap::fromImage(dstImg));
    dstWin->show();
    dstWin->raise();
    dstWin->activateWindow();
}

void MainWindow::showThreshold()
{
    if (img.isNull())
        return;

    calcHist(&img, mtx);
    const int thr = getThreshold(mtx);
    getBinaryImage(&img, &dstImg, thr);

    // 以直方圖檢查二值化後的 0（黑）與 255（白）像素數量
    unsigned int binHist[hisSize] = {0};
    calcHist(&dstImg, binHist);
    qDebug().noquote() << QStringLiteral("[Binary Result] T=%1 | 黑(0)=%2, 白(255)=%3")
                              .arg(thr)
                              .arg(binHist[0])
                              .arg(binHist[255]);

    dstWin->setWindowTitle(
        QStringLiteral("二值化 (T=%1 | 黑=%2, 白=%3)").arg(thr).arg(binHist[0]).arg(binHist[255]));
    dstWin->resize(dstImg.size().expandedTo(QSize(240, 180)).boundedTo(QSize(720, 540)));
    dstWin->setPixmap(QPixmap::fromImage(dstImg));
    dstWin->show();
    dstWin->raise();
    dstWin->activateWindow();

    statusBar()->showMessage(
        QStringLiteral("二值化完成 | T=%1 | 黑(0)=%2, 白(255)=%3")
            .arg(thr)
            .arg(binHist[0])
            .arg(binHist[255]),
        5000);
}

void MainWindow::showInteractiveThreshold()
{
    if (img.isNull())
        return;

    calcHist(&img, mtx);
    const int initThr = getThreshold(mtx);
    tWin->setSourceImage(img, initThr);
    tWin->show();
    tWin->raise();
    tWin->activateWindow();
}