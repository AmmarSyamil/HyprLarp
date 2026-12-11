#include "WorkspaceArea.hpp"

#include "VideoArea.hpp"

#include <QBrush>
#include <QFont>
#include <QFontMetrics>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QPen>
#include <QRegion>
#include <QStatusBar>

#include <algorithm>

namespace HyprLarp::GUI {

WorkspaceArea::WorkspaceArea(QSize displaySize, QSize videoSize, QWidget* parent)
    : QWidget(parent), displayRatio_(displaySize), videoRatio_(videoSize), videoArea_(nullptr),
      debugLabel_(nullptr), noVideoLabel_(nullptr), currentWorkspaceRect_(0, 0, 0, 0),
      videoBaseSize_(0, 0) {
    setMinimumSize(200, 150);
    setObjectName("WorkspaceArea");
}

void WorkspaceArea::resizeEvent(QResizeEvent*) {
    updateLayout();
}

void WorkspaceArea::updateLayout() {
    int parentW = width();
    int parentH = height();

    if (parentW <= 0 || parentH <= 0)
        return;

    int mw = displayRatio_.width();
    int mh = displayRatio_.height();
    double monitorAspect = (double)mw / mh;

    double maxW = parentW * 0.9;
    double maxH = parentH * 0.9;

    int targetW = (int)maxW;
    int targetH = (int)(targetW / monitorAspect);

    if (targetH > maxH) {
        targetH = (int)maxH;
        targetW = (int)(targetH * monitorAspect);
    }

    targetW = std::max(1, targetW);
    targetH = std::max(1, targetH);

    currentWorkspaceRect_ = QRect(0, 0, targetW, targetH);
    currentWorkspaceRect_.moveCenter(rect().center());

    int vw = videoRatio_.width();
    int vh = videoRatio_.height();
    double scale = (double)targetW / mw;

    int baseW = (int)(vw * scale);
    int baseH = (int)(vh * scale);
    videoBaseSize_ = QSize(baseW, baseH);

    if (noVideoLabel_) {
        noVideoLabel_->setGeometry(currentWorkspaceRect_);
    }

    if (!videoArea_) {
        update();
        return;
    }

    if (videoArea_->realRect_.width() > 0) {
        QRect ws = currentWorkspaceRect_;
        QRect realR = videoArea_->realRect_;

        int wx = (int)((realR.x() / (double)mw) * ws.width() + ws.x());
        int wy = (int)((realR.y() / (double)mh) * ws.height() + ws.y());
        int ww = (int)((realR.width() / (double)mw) * ws.width());
        int wh = (int)((realR.height() / (double)mh) * ws.height());

        QRect vRect(wx, wy, std::max(20, ww), std::max(20, wh));
        videoArea_->setGeometry(vRect);

        if (vw > 0) {
            videoArea_->currentScale_ = realR.width() / (double)vw;
        }
    } else {
        QRect videoGeo(0, 0, baseW, baseH);
        videoGeo.moveCenter(currentWorkspaceRect_.center());
        videoArea_->setGeometry(videoGeo);
        videoArea_->currentScale_ = 1.0;
        videoArea_->updateRealGeometry();
    }

    updateDebugInfo();
    updateVideoMask();
}

void WorkspaceArea::updateVideoMask() {
    if (!videoArea_)
        return;

    QRect videoRect = videoArea_->geometry();
    QRect intersected = videoRect.intersected(currentWorkspaceRect_);

    if (intersected.width() <= 0 || intersected.height() <= 0) {
        videoArea_->setMask(QRegion(0, 0, 0, 0));
    } else {
        int localX = intersected.x() - videoRect.x();
        int localY = intersected.y() - videoRect.y();
        QRect localRect(localX, localY, intersected.width(), intersected.height());
        videoArea_->setMask(QRegion(localRect));
    }
}

void WorkspaceArea::resetVideo() {
    if (videoArea_) {
        videoArea_->realRect_ = QRect(0, 0, 0, 0);
        updateLayout();
    }
}

void WorkspaceArea::updateDebugInfo() {
    if (debugLabel_ && videoArea_) {
        int vw = videoRatio_.width();
        int vh = videoRatio_.height();
        double scale = videoArea_->currentScale_;

        QRect rr = videoArea_->realRect_;
        QString msg = QString("Monitor: %1×%2    Video: %3×%4    Scale: ×%5\n"
                              "Real pos: %6, %7    Real size: %8×%9")
                          .arg(displayRatio_.width())
                          .arg(displayRatio_.height())
                          .arg(vw)
                          .arg(vh)
                          .arg(scale, 0, 'f', 2)
                          .arg(rr.x())
                          .arg(rr.y())
                          .arg(rr.width())
                          .arg(rr.height());

        debugLabel_->setText(msg);
        debugLabel_->adjustSize();
        debugLabel_->move(8, height() - debugLabel_->height() - 8);
    }

    // Status bar update
    QWidget* p = parentWidget();
    while (p) {
        QMainWindow* mw = qobject_cast<QMainWindow*>(p);
        if (mw && mw->statusBar()) {
            if (videoArea_) {
                mw->statusBar()->showMessage(
                    QString("Video: %1×%2   |   Scale: ×%3   |   Real: %4,%5  %6×%7")
                        .arg(videoRatio_.width())
                        .arg(videoRatio_.height())
                        .arg(videoArea_->currentScale_, 0, 'f', 2)
                        .arg(videoArea_->realRect_.x())
                        .arg(videoArea_->realRect_.y())
                        .arg(videoArea_->realRect_.width())
                        .arg(videoArea_->realRect_.height()));
            } else {
                mw->statusBar()->showMessage("No video loaded — press Ctrl+O to open one.");
            }
            break;
        }
        p = p->parentWidget();
    }
}

void WorkspaceArea::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Workspace background
    painter.fillRect(currentWorkspaceRect_, QBrush(QColor(0, 255, 0, 12)));

    // Grid lines (10×10)
    painter.setPen(QPen(QColor(0, 255, 0, 25), 1));
    int steps = 10;
    for (int i = 1; i < steps; i++) {
        int x = currentWorkspaceRect_.x() + (currentWorkspaceRect_.width() * i) / steps;
        int y = currentWorkspaceRect_.y() + (currentWorkspaceRect_.height() * i) / steps;
        painter.drawLine(x, currentWorkspaceRect_.top(), x, currentWorkspaceRect_.bottom());
        painter.drawLine(currentWorkspaceRect_.left(), y, currentWorkspaceRect_.right(), y);
    }

    // Center crosshair
    painter.setPen(QPen(QColor(0, 255, 0, 50), 1, Qt::DashLine));
    QPoint c = currentWorkspaceRect_.center();
    painter.drawLine(currentWorkspaceRect_.left(), c.y(), currentWorkspaceRect_.right(), c.y());
    painter.drawLine(c.x(), currentWorkspaceRect_.top(), c.x(), currentWorkspaceRect_.bottom());

    // Border
    painter.setPen(QPen(QColor(0, 255, 0, 180), 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(currentWorkspaceRect_);

    // Corner ticks on workspace
    painter.setPen(QPen(QColor(0, 255, 0, 200), 3));
    int tick = 12;
    QRect wr = currentWorkspaceRect_;
    // TL
    painter.drawLine(wr.topLeft(), wr.topLeft() + QPoint(tick, 0));
    painter.drawLine(wr.topLeft(), wr.topLeft() + QPoint(0, tick));
    // TR
    painter.drawLine(wr.topRight(), wr.topRight() + QPoint(-tick, 0));
    painter.drawLine(wr.topRight(), wr.topRight() + QPoint(0, tick));
    // BL
    painter.drawLine(wr.bottomLeft(), wr.bottomLeft() + QPoint(tick, 0));
    painter.drawLine(wr.bottomLeft(), wr.bottomLeft() + QPoint(0, -tick));
    // BR
    painter.drawLine(wr.bottomRight(), wr.bottomRight() + QPoint(-tick, 0));
    painter.drawLine(wr.bottomRight(), wr.bottomRight() + QPoint(0, -tick));

    // Monitor dimension label
    QFont labelFont("Segoe UI", 9);
    labelFont.setBold(true);
    painter.setFont(labelFont);
    QString monLabel =
        QString("Monitor  %1×%2").arg(displayRatio_.width()).arg(displayRatio_.height());
    QFontMetrics fm(labelFont);
    int lw = fm.horizontalAdvance(monLabel) + 14;
    int lh = fm.height() + 4;
    QRect lblRect(QPoint(wr.x() + 6, wr.y() + 6), QSize(lw, lh));
    painter.setBrush(QBrush(QColor(0, 0, 0, 200)));
    painter.setPen(QPen(QColor(0, 255, 0, 80), 1));
    painter.drawRoundedRect(lblRect, 4, 4);
    painter.setPen(QColor(0, 255, 0));
    painter.drawText(lblRect, Qt::AlignCenter, monLabel);
}

void WorkspaceArea::initUi(const std::optional<QRect>& initialVideoRect) {
    // Empty-state label
    noVideoLabel_ = new QLabel(this);
    noVideoLabel_->setAlignment(Qt::AlignCenter);
    noVideoLabel_->setTextFormat(Qt::RichText);
    noVideoLabel_->setText("<div style='text-align:center;'>"
                           "<div style='font-size:22px; font-weight:bold; color:#6e7681; "
                           "margin-bottom:8px;'>No Video Loaded</div>"
                           "<div style='font-size:13px; color:#484f58;'>Click <b>Open Video</b> or "
                           "press <b>Ctrl+O</b> to begin</div>"
                           "</div>");
    noVideoLabel_->setStyleSheet("QLabel {"
                                 "  background-color: rgba(22, 19, 18, 220);"
                                 "  border: 2px dashed #4a3f37;"
                                 "  border-radius: 10px;"
                                 "  padding: 30px;"
                                 "}");
    noVideoLabel_->setVisible(false);

    // Debug info panel
    debugLabel_ = new QLabel(this);
    debugLabel_->setStyleSheet("QLabel {"
                               "  background-color: rgba(22, 19, 18, 230);"
                               "  color: #a89888;"
                               "  padding: 6px 10px;"
                               "  border-radius: 6px;"
                               "  border: 1px solid #4a3f37;"
                               "  font-family: 'Cascadia Code', 'Consolas', monospace;"
                               "  font-size: 11px;"
                               "}");

    if (videoRatio_ != QSize(0, 0)) {
        createVideoArea();
        if (initialVideoRect) {
            videoArea_->realRect_ = *initialVideoRect;
        }
    }

    updateLayout();
    if (!initialVideoRect) {
        noVideoLabel_->setVisible(true);
    }
}

void WorkspaceArea::setVideo(QSize ratio) {
    videoRatio_ = ratio;
    if (!videoArea_) {
        createVideoArea();
    } else {
        videoArea_->videoRatio_ = ratio;
        videoArea_->realRect_ = QRect(0, 0, 0, 0);
    }

    updateLayout();
    videoArea_->update();
}

std::optional<QRect> WorkspaceArea::videoGeometry() {
    if (!videoArea_)
        return std::nullopt;

    videoArea_->updateRealGeometry();
    return videoArea_->realRect_;
}

void WorkspaceArea::createVideoArea() {
    if (videoArea_)
        return;

    videoArea_ = new VideoArea(displayRatio_, videoRatio_, this);
    videoArea_->setCursor(Qt::OpenHandCursor);
    videoArea_->show();

    if (noVideoLabel_) {
        noVideoLabel_->setVisible(false);
    }
}

} // namespace HyprLarp::GUI
