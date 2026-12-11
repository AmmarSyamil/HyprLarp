#include "MainWindow.hpp"

#include "WorkspaceArea.hpp"
#include "config/Config.hpp"

#include <QApplication>
#include <QDebug>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QShortcut>
#include <QStatusBar>
#include <QVBoxLayout>

#include <opencv2/videoio.hpp>

#include <exception>
#include <filesystem>

namespace HyprLarp::GUI {

namespace {

QSize getMonitorResolution() {
    QScreen* screen = QApplication::primaryScreen();
    if (screen) {
        QRect geometry = screen->availableGeometry();
        return QSize(geometry.width(), geometry.height());
    }
    return QSize(1920, 1080);
}

QSize getVideoResolution(const QString& path) {
    cv::VideoCapture cap(path.toStdString());
    if (!cap.isOpened()) {
        qDebug() << "Error: Failed to open video" << path;
        return QSize(640, 480);
    }
    int width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    int height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    cap.release();
    return QSize(width, height);
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("HyprLarp Configuration Tools");
    resize(960, 680);
    setMinimumSize(600, 440);

    // Center window on screen
    QScreen* screen = QApplication::primaryScreen();
    if (screen) {
        QRect sg = screen->availableGeometry();
        move((sg.width() - width()) / 2 + sg.x(), (sg.height() - height()) / 2 + sg.y());
    }

    QSize monitorRatio = getMonitorResolution();
    const auto configVideoRect = loadConfig();

    qDebug() << "Monitor:" << monitorRatio.width() << "x" << monitorRatio.height();
    if (videoRatio_ != QSize(0, 0)) {
        qDebug() << "Loaded Video:" << videoRatio_.width() << "x" << videoRatio_.height();
    }

    // Central widget
    QWidget* centralWidget = new QWidget(this);
    centralWidget->setObjectName("CentralWidget");
    setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Header Widget (Top Area)
    QWidget* headerWidget = new QWidget(centralWidget);
    headerWidget->setObjectName("HeaderWidget");
    QVBoxLayout* headerLayout = new QVBoxLayout(headerWidget);
    headerLayout->setContentsMargins(20, 15, 20, 10);
    headerLayout->setSpacing(4);

    QLabel* titleLabel = new QLabel("HyprLarp Configuration Tools", headerWidget);
    titleLabel->setObjectName("AppTitle");
    headerLayout->addWidget(titleLabel);

    QLabel* subtitleLabel =
        new QLabel("Drag the overlay to reposition · Drag corners to resize · Press Esc to reset",
                   headerWidget);
    subtitleLabel->setObjectName("AppSubtitle");
    headerLayout->addWidget(subtitleLabel);

    QLabel* filePathLabel = new QLabel("No video file loaded", headerWidget);
    filePathLabel->setObjectName("FilePathLabel");
    headerLayout->addWidget(filePathLabel);

    mainLayout->addWidget(headerWidget);

    // Workspace Wrapper (Middle Area)
    QWidget* wsWrapper = new QWidget(centralWidget);
    wsWrapper->setObjectName("WsWrapper");
    QVBoxLayout* wsLayout = new QVBoxLayout(wsWrapper);
    wsLayout->setContentsMargins(20, 20, 20, 20);
    wsLayout->setSpacing(0);

    workspace_ = new WorkspaceArea(monitorRatio, videoRatio_);
    wsLayout->addWidget(workspace_);
    mainLayout->addWidget(wsWrapper, 1);

    // Footer Widget (Bottom Area)
    QWidget* footerWidget = new QWidget(centralWidget);
    footerWidget->setObjectName("FooterWidget");
    QHBoxLayout* controlsLayout = new QHBoxLayout(footerWidget);
    controlsLayout->setContentsMargins(20, 10, 20, 15);
    controlsLayout->setSpacing(10);

    QPushButton* openBtn = new QPushButton("Open Video");
    openBtn->setObjectName("PrimaryBtn");
    openBtn->setToolTip("Open a video file  (Ctrl+O)");
    QObject::connect(openBtn, &QPushButton::clicked, [this]() { this->openVideo(); });
    controlsLayout->addWidget(openBtn);

    QPushButton* saveBtn = new QPushButton("Save Config");
    saveBtn->setToolTip("Save corner positions to config  (Ctrl+S)");
    QObject::connect(saveBtn, &QPushButton::clicked, [this]() { this->saveConfig(); });
    controlsLayout->addWidget(saveBtn);

    controlsLayout->addStretch();

    QPushButton* resetBtn = new QPushButton("Reset");
    resetBtn->setObjectName("DangerBtn");
    resetBtn->setToolTip("Reset position and size  (Esc)");
    QObject::connect(resetBtn, &QPushButton::clicked, [this]() { this->workspace_->resetVideo(); });
    controlsLayout->addWidget(resetBtn);

    QPushButton* exitBtn = new QPushButton("Exit");
    exitBtn->setToolTip("Close application  (Ctrl+Q)");
    QObject::connect(exitBtn, &QPushButton::clicked, this, &QMainWindow::close);
    controlsLayout->addWidget(exitBtn);

    mainLayout->addWidget(footerWidget);

    workspace_->initUi(configVideoRect);

    if (!videoPath_.isEmpty()) {
        filePathLabel->setText("File: " + QFileInfo(videoPath_).fileName());
        statusBar()->showMessage(QString("Loaded: %1  (%2×%3)")
                                     .arg(QFileInfo(videoPath_).fileName())
                                     .arg(videoRatio_.width())
                                     .arg(videoRatio_.height()),
                                 5000);
    }

    // Keyboard shortcuts
    new QShortcut(QKeySequence("Ctrl+O"), this, [this]() { this->openVideo(); });
    new QShortcut(QKeySequence("Ctrl+S"), this, [this]() { this->saveConfig(); });
    new QShortcut(QKeySequence("Escape"), this, [this]() { this->workspace_->resetVideo(); });
    new QShortcut(QKeySequence("R"), this, [this]() { this->workspace_->resetVideo(); });
    new QShortcut(QKeySequence("Ctrl+Q"), this, [this]() { this->close(); });
}

std::optional<QRect> MainWindow::loadConfig() {
    try {
        const auto config = Config::loadConfig();
        const QString vPath = QString::fromStdString(config.videoPath.string());
        if (vPath.isEmpty() || !QFileInfo::exists(vPath)) {
            qDebug() << "Configured video not found:" << vPath
                     << "— select it again with Open Video.";
            return std::nullopt;
        }

        videoRatio_ = getVideoResolution(vPath);
        videoPath_ = vPath;
        const auto rect = config.videoRect();
        return QRect(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
    } catch (const std::exception& error) {
        qDebug() << "Could not load config:" << error.what();
        return std::nullopt;
    }
}

void MainWindow::openVideo() {
    QString filepath = QFileDialog::getOpenFileName(
        this, "Open Video File", "", "Video Files (*.mp4 *.avi *.mkv *.mov *.webm *.flv)");
    if (!filepath.isEmpty()) {
        videoPath_ = filepath;
        videoRatio_ = getVideoResolution(filepath);

        workspace_->setVideo(videoRatio_);

        // Update File Path Label
        QLabel* lbl = centralWidget()->findChild<QLabel*>("FilePathLabel");
        if (lbl) {
            lbl->setText("File: " + QFileInfo(filepath).fileName());
        }

        statusBar()->showMessage(QString("Loaded: %1  (%2×%3)")
                                     .arg(QFileInfo(filepath).fileName())
                                     .arg(videoRatio_.width())
                                     .arg(videoRatio_.height()),
                                 4000);
    }
}

void MainWindow::saveConfig() {
    const auto rect = workspace_->videoGeometry();
    if (videoPath_.isEmpty() || !rect) {
        statusBar()->showMessage("Nothing to save — no video loaded.", 3000);
        qDebug() << "No video loaded to save.";
        return;
    }

    try {
        Config::Config config;
        config.videoPath = std::filesystem::path(videoPath_.toStdString());
        const int left = rect->x();
        const int top = rect->y();
        // Config coordinates use exclusive right/bottom edges, unlike QRect.
        const int right = left + rect->width();
        const int bottom = top + rect->height();
        config.corners = {{{left, top}, {right, top}, {left, bottom}, {right, bottom}}};

        const QString path = QString::fromStdString(Config::configPath().string());
        Config::saveConfig(config);
        statusBar()->showMessage(QString("Config saved → %1").arg(path), 4000);
    } catch (const std::exception& error) {
        qWarning() << "Could not save config:" << error.what();
        statusBar()->showMessage(
            QString("Could not save config: %1").arg(QString::fromUtf8(error.what())), 6000);
    }
}

} // namespace HyprLarp::GUI
