#include "config/Config.hpp"
#include "gui/MainWindow.hpp"
#include "gui/VideoArea.hpp"

#include <QApplication>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <iostream>

namespace {

void movePointer(QWidget& widget, QPoint start, QPoint delta) {
    const QPoint origin = widget.mapToGlobal(start);
    QMouseEvent press(QEvent::MouseButtonPress, start, origin, Qt::LeftButton, Qt::LeftButton,
                      Qt::NoModifier);
    QApplication::sendEvent(&widget, &press);
    const QPoint destination = origin + delta;
    QMouseEvent move(QEvent::MouseMove, widget.mapFromGlobal(destination), destination,
                     Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&widget, &move);
    QMouseEvent release(QEvent::MouseButtonRelease, widget.mapFromGlobal(destination), destination,
                        Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(&widget, &release);
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2)
        return 1;
    const std::filesystem::path video = argv[1];
    QApplication app(argc, argv);
    const QTemporaryDir directory;
    if (!directory.isValid())
        return 1;
    qputenv("XDG_CONFIG_HOME", directory.path().toUtf8());

    namespace Config = HyprLarp::Config;
    Config::saveConfig({video, {{{40, 40}, {240, 40}, {40, 140}, {240, 140}}}});
    HyprLarp::GUI::MainWindow window;
    window.show();
    app.processEvents();
    const auto* label = window.findChild<QLabel*>("FilePathLabel");
    if (!label || !label->text().contains(QString::fromStdString(video.filename().string()))) {
        std::cerr << "GUI did not load the configured clip\n";
        return 1;
    }
    auto* overlay = window.findChild<HyprLarp::GUI::VideoArea*>();
    if (!overlay)
        return 1;
    const auto initial = overlay->geometry();
    const QPoint moveBy(20, 10);
    movePointer(*overlay, overlay->rect().center(), moveBy);
    if (overlay->geometry() != initial.translated(moveBy)) {
        std::cerr << "GUI overlay did not move\n";
        return 1;
    }
    movePointer(*overlay, overlay->rect().bottomRight(), {20, 20});
    if (overlay->width() <= initial.width() || overlay->height() <= initial.height()) {
        std::cerr << "GUI overlay did not resize\n";
        return 1;
    }

    for (auto* button : window.findChildren<QPushButton*>()) {
        if (button->text() != "Save Config")
            continue;
        button->click();
        if (window.statusBar()->currentMessage().contains("saved", Qt::CaseInsensitive) &&
            Config::loadConfig().videoPath == video)
            return 0;
        std::cerr << "GUI did not save the config\n";
        return 1;
    }
    return 1;
}
