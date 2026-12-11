#include "Gui.hpp"

#include "MainWindow.hpp"
#include "Style.hpp"

#include <QApplication>
#include <QFont>

namespace HyprLarp::GUI {

int run(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Global font
    QFont appFont("Segoe UI", 10);
    app.setFont(appFont);

    // Global stylesheet
    app.setStyleSheet(kAppQSS);

    MainWindow window;
    window.showFullScreen();
    window.show();
    return app.exec();
}

} // namespace HyprLarp::GUI
