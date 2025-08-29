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
    , mediaPlayer(new QMediaPlayer(this))
    , videoWidget(new QVideoWidget(this))
{
    ui->setupUi(this);
    ui->progressBar->setValue(0);

    // ---------------- Video Preview Setup ----------------
    // Place the videoWidget inside a placeholder QWidget
    QVBoxLayout *layout = new QVBoxLayout(ui->videoPlaceholder);
    layout->setContentsMargins(0, 0, 0, 0);  // remove spacing
    layout->addWidget(videoWidget);

    // Setup media player
    QAudioOutput *audioOutput = new QAudioOutput(this);
    mediaPlayer->setAudioOutput(audioOutput);
    mediaPlayer->setVideoOutput(videoWidget);

    // Connect playback buttons
    connect(ui->btnPlay,  &QPushButton::clicked, this, &MainWindow::playVideo);
    connect(ui->btnPause, &QPushButton::clicked, this, &MainWindow::pauseVideo);
    connect(ui->btnStop,  &QPushButton::clicked, this, &MainWindow::stopVideo);

    // Connect slider to mediaPlayer position
    connect(mediaPlayer, &QMediaPlayer::positionChanged, this, &MainWindow::updatePosition);
    connect(mediaPlayer, &QMediaPlayer::durationChanged, [this](qint64 dur){
        ui->sliderVideo->setMaximum(static_cast<int>(dur));
    });
    connect(ui->sliderVideo, &QSlider::sliderMoved, this, &MainWindow::setPosition);

    // ---------------- Conversion Buttons ----------------
    connect(ui->btnSelFile, &QPushButton::clicked, this, &MainWindow::selectInputFile);
    connect(ui->btnConvert, &QPushButton::clicked, this, &MainWindow::startConversion);
    connect(ui->btnCancel,  &QPushButton::clicked, this, &MainWindow::stopConversion);

    // FFmpeg process signals
    connect(ffmpegProcess, &QProcess::readyReadStandardOutput, this, &MainWindow::readProgressOutput);
    connect(ffmpegProcess, &QProcess::readyReadStandardError, this, &MainWindow::readProcessOutput);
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

void MainWindow::stopConversion()
{
    if (ffmpegProcess->state() == QProcess::Running) {
        ffmpegProcess->kill();   // or ffmpegProcess->terminate();
        ui->txtLog->append("❌ Conversion cancelled by user.");
        ui->progressBar->setValue(0);
    }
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

void MainWindow::playVideo()
{
    if (!inputFilePath.isEmpty()) {
        mediaPlayer->setSource(QUrl::fromLocalFile(inputFilePath));
        mediaPlayer->play();
    }
}

void MainWindow::pauseVideo() { mediaPlayer->pause(); }

void MainWindow::stopVideo()  { mediaPlayer->stop(); }

void MainWindow::updatePosition(qint64 pos) { ui->sliderVideo->setValue(static_cast<int>(pos)); }

void MainWindow::setPosition(int pos) { mediaPlayer->setPosition(pos); }
