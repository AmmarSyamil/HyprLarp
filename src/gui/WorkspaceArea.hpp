#pragma once

#include <QRect>
#include <QSize>
#include <QWidget>

#include <optional>

class QLabel;

namespace HyprLarp::GUI {

class VideoArea;

class WorkspaceArea : public QWidget {
    Q_OBJECT

  public:
    WorkspaceArea(QSize displaySize, QSize videoSize, QWidget* parent = nullptr);

    void initUi(const std::optional<QRect>& initialVideoRect);
    void setVideo(QSize ratio);
    void resetVideo();
    std::optional<QRect> videoGeometry();

  protected:
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

  private:
    friend class VideoArea;

    void updateLayout();
    void updateVideoMask();
    void updateDebugInfo();
    void createVideoArea();

    QSize displayRatio_;
    QSize videoRatio_;
    VideoArea* videoArea_;
    QLabel* debugLabel_;
    QLabel* noVideoLabel_;
    QRect currentWorkspaceRect_;
    QSize videoBaseSize_;
};

} // namespace HyprLarp::GUI
