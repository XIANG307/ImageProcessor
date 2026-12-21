#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QImage>
#include <QMainWindow>
#include <QString>

class QAction;
class QCloseEvent;
class QLabel;
class QScrollArea;
class ImageThreshold;

constexpr int hisSize = 256;
constexpr int H = hisSize;
constexpr int W = hisSize;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

    bool loadFile(const QString &fileName);
    void calcHist(const QImage *srcImg, unsigned int *hisMtx);
    void drawHistogram(const unsigned int *hisMtx, QImage *rsltImg);
    int getThreshold(const unsigned int *hisMtx);
    void getBinaryImage(const QImage *srcImg, QImage *rsltImg, int TH);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onOpenImage();
    void onSaveImage();
    void onZoomIn();
    void onZoomOut();
    void onResetZoom();
    void showFlipPreview();
    void showHistogram();
    void showThreshold();
    void showInteractiveThreshold();

private:
    void createActions();
    void createMenus();
    void createToolBars();
    void setupWorkspace();
    void updateDisplay();
    void setImageActionsEnabled(bool enabled);

    QAction *actionOpen = nullptr;
    QAction *actionSave = nullptr;
    QAction *actionExit = nullptr;
    QAction *actionZoomIn = nullptr;
    QAction *actionZoomOut = nullptr;
    QAction *actionResetZoom = nullptr;
    QAction *actionFlipPreview = nullptr;
    QAction *actionHistogram = nullptr;
    QAction *actionThreshold = nullptr;
    QAction *actionInteractiveThreshold = nullptr;

    QScrollArea *scrollArea = nullptr;
    QLabel *workspaceLabel = nullptr;
    QLabel *dstWin = nullptr;
    QLabel *flipWin = nullptr;
    ImageThreshold *tWin = nullptr;

    QImage img;
    QImage dstImg;
    QString currentFilePath;
    double zoomFactor = 1.0;
    unsigned int mtx[hisSize] = {0};
};

#endif // MAINWINDOW_H