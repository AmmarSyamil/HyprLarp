#pragma once

namespace HyprLarp::GUI {

//  Style Constants (Warm Espresso Theme)
// ─────────────────────────────────────────────
inline constexpr char kAppQSS[] = R"(
    QMainWindow, QWidget#CentralWidget { background-color: #161312; }

    QWidget#HeaderWidget {
        background-color: #242020;
        border-bottom: 2px solid #5c4a42;
    }
    QWidget#FooterWidget {
        background-color: #242020;
        border-top: 2px solid #5c4a42;
    }

    QLabel { color: #f0e6d2; }

    QLabel#AppTitle {
        font-size: 20px;
        font-weight: bold;
        color: #ffffff;
        padding: 2px 0px;
    }
    QLabel#AppSubtitle {
        font-size: 12px;
        color: #a89888;
        padding-bottom: 4px;
    }
    QLabel#FilePathLabel {
        font-size: 13px;
        font-weight: bold;
        color: #d9a05b;
        padding-bottom: 6px;
    }

    QPushButton {
        background-color: #3a322c;
        color: #f0e6d2;
        border: 1px solid #5c4a42;
        border-radius: 6px;
        padding: 8px 18px;
        font-size: 13px;
        font-weight: 600;
        min-width: 80px;
    }
    QPushButton:hover {
        background-color: #4a3f37;
        border-color: #8c7a6e;
        color: #ffffff;
    }
    QPushButton:pressed {
        background-color: #2a2522;
    }

    QPushButton#PrimaryBtn {
        background-color: #3a6b38;
        border: 1px solid #4d8a4a;
        color: #ffffff;
    }
    QPushButton#PrimaryBtn:hover {
        background-color: #4d8a4a;
        border-color: #63a660;
    }
    QPushButton#PrimaryBtn:pressed {
        background-color: #2d572c;
    }

    QPushButton#DangerBtn {
        background-color: #3a322c;
        border: 1px solid #8a2d2d;
        color: #e57373;
    }
    QPushButton#DangerBtn:hover {
        background-color: #4a2a2a;
        border-color: #b34141;
        color: #ff8a8a;
    }

    QStatusBar {
        background-color: #161312;
        color: #a89888;
        border-top: 1px solid #2a2522;
        font-size: 12px;
    }
    QStatusBar::item { border: none; }
)";

} // namespace HyprLarp::GUI
