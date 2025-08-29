#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QProcess>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QVBoxLayout>
#include <QAudioOutput>


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    QString inputFilePath;
    QProcess *ffmpegProcess;
    qint64 totalDurationMs = 0;

    // For video preview
    QMediaPlayer *mediaPlayer;
    QVideoWidget *videoWidget;


private slots:
    void selectInputFile();
    void startConversion();
    void stopConversion();
    void readProcessOutput();
    void readProgressOutput();
    void processFinished(int exitCode, QProcess::ExitStatus status);

    // Video preview controls
    void playVideo();
    void pauseVideo();
    void stopVideo();
    void updatePosition(qint64 position);
    void setPosition(int position);
};
#endif // MAINWINDOW_H
