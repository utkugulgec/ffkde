#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>
#include <QFileInfo>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , ffmpegProcess(new QProcess(this))
{
    ui->setupUi(this);
    ui->progressBar->setValue(0);

    // Buttons
    connect(ui->btnSelFile, &QPushButton::clicked, this, &MainWindow::selectInputFile);
    connect(ui->btnConvert, &QPushButton::clicked, this, &MainWindow::startConversion);

    // FFmpeg process signals
    connect(ffmpegProcess, &QProcess::readyReadStandardOutput, this, &MainWindow::readProgressOutput); // progress
    connect(ffmpegProcess, &QProcess::readyReadStandardError, this, &MainWindow::readProcessOutput);   // logs
    connect(ffmpegProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &MainWindow::processFinished);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------------------- Slots ----------------------

void MainWindow::selectInputFile()
{
    QString filePath = QFileDialog::getOpenFileName(this, "Select Video File", "", "Videos (*.mp4 *.mkv *.avi)");
    if (!filePath.isEmpty()) {
        inputFilePath = filePath;
        ui->txtLog->append("Selected file: " + filePath);
    }
}

void MainWindow::startConversion()
{
    if (inputFilePath.isEmpty()) {
        QMessageBox::warning(this, "Error", "Please select an input file first.");
        return;
    }

    // Reset progress bar
    ui->progressBar->setValue(0);
    ui->txtLog->append("Starting conversion...");

    // Step 1: Get total duration using ffprobe
    QProcess probe;
    probe.start("C:/ffmpeg/bin/ffprobe.exe",
                {"-v", "error", "-show_entries", "format=duration",
                 "-of", "default=noprint_wrappers=1:nokey=1", inputFilePath});
    probe.waitForFinished();
    QString durationStr = probe.readAllStandardOutput().trimmed();
    totalDurationMs = durationStr.toDouble() * 1000.0;

    // Step 2: Build output path and ffmpeg arguments
    QString outputFormat = ui->comboFormat->currentText().toLower();
    QString outputFilePath = QFileInfo(inputFilePath).absolutePath() + "/converted_output." + outputFormat;

    QStringList arguments;
    arguments << "-y"
              << "-i" << inputFilePath
              << "-c:v" << "libx264" << "-preset" << "fast"
              << "-c:a" << "aac"
              << outputFilePath
              << "-progress" << "pipe:1";  // FFmpeg progress in stdout

    ui->txtLog->append("Running: ffmpeg " + arguments.join(" "));
    ffmpegProcess->start("ffmpeg", arguments);
}

void MainWindow::readProcessOutput()
{
    QByteArray errorOutput = ffmpegProcess->readAllStandardError();
    if (!errorOutput.isEmpty()) {
        ui->txtLog->append(QString::fromLocal8Bit(errorOutput));
    }
}

void MainWindow::readProgressOutput()
{
    while (ffmpegProcess->canReadLine()) {
        QByteArray line = ffmpegProcess->readLine().trimmed();
        QString str(line);

        if (str.startsWith("out_time_ms=")) {
            qint64 current = str.section('=', 1, 1).toLongLong();
            int percent = totalDurationMs > 0 ? int((current * 100) / totalDurationMs) : 0;
            ui->progressBar->setValue(percent);
        }
        else if (str.startsWith("progress=end")) {
            ui->progressBar->setValue(100);
        }
    }
}

void MainWindow::processFinished(int exitCode, QProcess::ExitStatus status)
{
    Q_UNUSED(status);
    if (exitCode == 0) {
        ui->txtLog->append("✅ Conversion finished successfully!");
    } else {
        ui->txtLog->append("❌ Conversion failed.");
    }
}
