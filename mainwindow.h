#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QProcess>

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

private slots:
    void selectInputFile();
    void startConversion();
    void readProcessOutput();
    void readProgressOutput();
    void processFinished(int exitCode, QProcess::ExitStatus status);
};
#endif // MAINWINDOW_H
