#pragma once

#include <QColor>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>
#include <QWidget>

namespace HyprLarp::GUI {

class WorkspaceArea;

class VideoArea : public QWidget {
    Q_OBJECT

  public:
    VideoArea(QSize monitorSize, QSize videoSize, QWidget* parent = nullptr);

  protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

  private:
    friend class WorkspaceArea;

    void updateRealGeometry();
    QRect getCornerRect(const QString& name) const;
    QPoint getCornerCenter(const QString& name) const;
    QString checkCornerHover(const QPoint& pos) const;
    void performResize(const QPoint& currentPos);

    QSize monitorRatio_;
    QSize videoRatio_;
    QColor bgColor_;
    QColor borderColor_;
    QColor handleColor_;
    int handleRadius_;
    int handleRadiusHover_;
    bool dragging_;
    bool resizing_;
    QString activeCorner_;
    QPoint startPos_;
    QRect widgetStartGeo_;
    double currentScale_;
    QRect realRect_;
    QString hoveredCorner_;
};

} // namespace HyprLarp::GUI
