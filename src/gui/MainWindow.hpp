#pragma once

#include <QMainWindow>
#include <QRect>
#include <QSize>
#include <QString>

#include <optional>

namespace HyprLarp::GUI {

class WorkspaceArea;

class MainWindow : public QMainWindow {
    Q_OBJECT

  public:
    explicit MainWindow(QWidget* parent = nullptr);

  private:
    std::optional<QRect> loadConfig();
    void openVideo();
    void saveConfig();

    QString videoPath_;
    QSize videoRatio_{0, 0};

    WorkspaceArea* workspace_;
};

} // namespace HyprLarp::GUI
