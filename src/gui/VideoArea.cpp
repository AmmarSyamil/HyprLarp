#include "VideoArea.hpp"

#include "WorkspaceArea.hpp"

#include <QBrush>
#include <QFont>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QRadialGradient>
#include <QStringList>

#include <algorithm>
#include <cmath>

namespace HyprLarp::GUI {

VideoArea::VideoArea(QSize monitorSize, QSize videoSize, QWidget* parent)
    : QWidget(parent), monitorRatio_(monitorSize), videoRatio_(videoSize),
      bgColor_(QColor(255, 0, 0, 25)), borderColor_(QColor(255, 0, 0)),
      handleColor_(QColor(255, 255, 0)), handleRadius_(5), handleRadiusHover_(8), dragging_(false),
      resizing_(false), currentScale_(1.0), realRect_(0, 0, 0, 0) {
    setMouseTracking(true);
    setAttribute(Qt::WA_Hover, true);
}

void VideoArea::updateRealGeometry() {
    if (!parent())
        return;
    WorkspaceArea* ws = static_cast<WorkspaceArea*>(parent());
    QRect wsRect = ws->currentWorkspaceRect_;
    int mw = ws->displayRatio_.width();
    int mh = ws->displayRatio_.height();

    if (wsRect.width() <= 0 || wsRect.height() <= 0)
        return;

    QRect vRect = geometry();

    double rx = (vRect.x() - wsRect.x()) / (double)wsRect.width() * mw;
    double ry = (vRect.y() - wsRect.y()) / (double)wsRect.height() * mh;
    double rw = vRect.width() / (double)wsRect.width() * mw;
    double rh = vRect.height() / (double)wsRect.height() * mh;

    realRect_ =
        QRect((int)std::round(rx), (int)std::round(ry), (int)std::round(rw), (int)std::round(rh));
}

QRect VideoArea::getCornerRect(const QString& name) const {
    QRect r = rect();
    int size = (!hoveredCorner_.isEmpty()) ? handleRadiusHover_ : handleRadius_;
    if (name == "TL")
        return QRect(r.topLeft() - QPoint(size, size), QSize(size * 2, size * 2));
    if (name == "TR")
        return QRect(r.topRight() - QPoint(-size, size), QSize(size * 2, size * 2));
    if (name == "BL")
        return QRect(r.bottomLeft() - QPoint(size, -size), QSize(size * 2, size * 2));
    if (name == "BR")
        return QRect(r.bottomRight() - QPoint(-size, -size), QSize(size * 2, size * 2));
    return QRect();
}

QPoint VideoArea::getCornerCenter(const QString& name) const {
    QRect r = rect();
    if (name == "TL")
        return r.topLeft();
    if (name == "TR")
        return r.topRight();
    if (name == "BL")
        return r.bottomLeft();
    if (name == "BR")
        return r.bottomRight();
    return QPoint();
}

QString VideoArea::checkCornerHover(const QPoint& pos) const {
    QStringList corners = {"TL", "TR", "BL", "BR"};
    for (const QString& name : corners) {
        QPoint center = getCornerCenter(name);
        QPoint diff = pos - center;
        int dist = diff.manhattanLength();
        if (dist <= handleRadiusHover_ * 1.5) {
            return name;
        }
    }
    return QString();
}

void VideoArea::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Fill
    painter.fillRect(rect(), QBrush(bgColor_));

    // Crosshair guides during resize
    if (resizing_ && !activeCorner_.isEmpty()) {
        QPoint ac = getCornerCenter(activeCorner_);
        painter.setPen(QPen(QColor(255, 255, 0, 70), 1, Qt::DashLine));
        painter.drawLine(0, ac.y(), width(), ac.y());
        painter.drawLine(ac.x(), 0, ac.x(), height());
    }

    // Center-alignment guides during drag
    if (dragging_ && parent()) {
        WorkspaceArea* ws = static_cast<WorkspaceArea*>(parent());
        QPoint wsCenter = mapFromParent(ws->currentWorkspaceRect_.center());
        QRect r = rect();
        if (std::abs(r.center().x() - wsCenter.x()) <= 6) {
            painter.setPen(QPen(QColor(0, 255, 120, 160), 2));
            painter.drawLine(wsCenter.x(), 0, wsCenter.x(), height());
        }
        if (std::abs(r.center().y() - wsCenter.y()) <= 6) {
            painter.setPen(QPen(QColor(0, 255, 120, 160), 2));
            painter.drawLine(0, wsCenter.y(), width(), wsCenter.y());
        }
    }

    // Border
    painter.setPen(QPen(borderColor_, 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(rect().adjusted(0, 0, -1, -1));

    // Dimension badge during interaction
    if (dragging_ || resizing_) {
        QFont badgeFont("Segoe UI", 9);
        badgeFont.setBold(true);
        painter.setFont(badgeFont);
        QString info = QString("%1×%2  (×%3)")
                           .arg(realRect_.width())
                           .arg(realRect_.height())
                           .arg(currentScale_, 0, 'f', 2);
        QFontMetrics fm(badgeFont);
        int tw = fm.horizontalAdvance(info) + 14;
        int th = fm.height() + 6;
        QRect badge(QPoint(4, 4), QSize(tw, th));
        painter.setBrush(QBrush(QColor(0, 0, 0, 210)));
        painter.setPen(QPen(QColor(255, 255, 0, 120), 1));
        painter.drawRoundedRect(badge, 4, 4);
        painter.setPen(QColor(255, 255, 0));
        painter.drawText(badge, Qt::AlignCenter, info);
    }

    // Corner handles with glow
    QStringList corners = {"TL", "TR", "BL", "BR"};
    for (const QString& name : corners) {
        bool active = (hoveredCorner_ == name) || (activeCorner_ == name);
        int radius = active ? handleRadiusHover_ : handleRadius_;
        QPoint center = getCornerCenter(name);

        // Glow halo
        if (active) {
            QRadialGradient glow(center, radius * 2.5);
            glow.setColorAt(0.0, QColor(255, 255, 0, 90));
            glow.setColorAt(1.0, QColor(255, 255, 0, 0));
            painter.setBrush(QBrush(glow));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(center, (int)(radius * 2.5), (int)(radius * 2.5));
        }

        // Handle body
        painter.setBrush(QBrush(handleColor_));
        painter.setPen(QPen(QColor(0, 0, 0, 200), 1));
        painter.drawEllipse(center, radius, radius);

        // Inner dot
        painter.setBrush(QBrush(QColor(180, 140, 0)));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(center, radius / 3, radius / 3);
    }
}

void VideoArea::mouseMoveEvent(QMouseEvent* event) {
    QPoint pos = event->position().toPoint();

    if (resizing_ && !activeCorner_.isEmpty()) {
        performResize(pos);
        if (activeCorner_ == "TL" || activeCorner_ == "BR") {
            setCursor(Qt::SizeFDiagCursor);
        } else {
            setCursor(Qt::SizeBDiagCursor);
        }
    } else if (dragging_) {
        setCursor(Qt::ClosedHandCursor);
        QPoint globalPos = event->globalPosition().toPoint();
        QPoint delta = globalPos - startPos_;
        move(widgetStartGeo_.topLeft() + delta);
    } else {
        QString corner = checkCornerHover(pos);
        if (corner != hoveredCorner_) {
            hoveredCorner_ = corner;
            update();
        }

        if (!corner.isEmpty()) {
            if (corner == "TL" || corner == "BR") {
                setCursor(Qt::SizeFDiagCursor);
            } else {
                setCursor(Qt::SizeBDiagCursor);
            }
        } else {
            setCursor(Qt::OpenHandCursor);
        }
    }
}

void VideoArea::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        QPoint pos = event->position().toPoint();
        QString corner = checkCornerHover(pos);

        // Qt already routes movement and release to the press target while the button is down.
        startPos_ = event->globalPosition().toPoint();
        widgetStartGeo_ = geometry();
        activeCorner_ = corner;
        resizing_ = !corner.isEmpty();
        dragging_ = !resizing_;
        if (dragging_)
            setCursor(Qt::ClosedHandCursor);

        update();
    }
}

void VideoArea::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        dragging_ = false;
        resizing_ = false;
        activeCorner_.clear();

        updateRealGeometry();

        if (parent()) {
            static_cast<WorkspaceArea*>(parent())->updateDebugInfo();
        }
        update();
    }
}

//  Calculation
void VideoArea::performResize(const QPoint& currentPos) {
    QRect currentGeo = geometry();
    QPoint center = currentGeo.center();

    QPoint mousePos = mapToParent(currentPos);
    int dx = std::abs(mousePos.x() - center.x());
    int dy = std::abs(mousePos.y() - center.y());

    int vw = videoRatio_.width();
    int vh = videoRatio_.height();

    int w_from_dx = dx * 2;
    int h_from_dy = dy * 2;

    int new_w = 0, new_h = 0;
    if ((double)w_from_dx * vh >= (double)h_from_dy * vw) {
        new_w = w_from_dx;
        new_h = (int)(new_w * (double)vh / vw);
    } else {
        new_h = h_from_dy;
        new_w = (int)(new_h * (double)vw / vh);
    }

    new_w = std::max(20, new_w);
    new_h = std::max(20, new_h);

    int baseW = 0;
    if (parent()) {
        baseW = static_cast<WorkspaceArea*>(parent())->videoBaseSize_.width();
    }
    if (baseW > 0) {
        currentScale_ = new_w / (double)baseW;
    }

    QRect newGeo(0, 0, new_w, new_h);
    newGeo.moveCenter(center);
    setGeometry(newGeo);

    updateRealGeometry();

    if (parent()) {
        static_cast<WorkspaceArea*>(parent())->updateDebugInfo();
    }
}

void VideoArea::moveEvent(QMoveEvent*) {
    if (parent()) {
        static_cast<WorkspaceArea*>(parent())->updateVideoMask();
    }
}

void VideoArea::resizeEvent(QResizeEvent*) {
    if (parent()) {
        static_cast<WorkspaceArea*>(parent())->updateVideoMask();
    }
}

} // namespace HyprLarp::GUI
