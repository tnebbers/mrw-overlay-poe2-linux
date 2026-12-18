// SPDX-License-Identifier: MIT
// KDE Plasma 6 Wayland overlay probe. Run from the repository root:
// g++ -fPIC -std=c++20 build/wayland-probe.cpp -o wayland-probe $(pkg-config --cflags --libs Qt6Widgets) -lLayerShellQtInterface
// ./wayland-probe --test
// ./wayland-probe --demo
// Copy an item with Ctrl+C, then run ./wayland-probe (or bind it to a KDE shortcut).
// Reads only the current clipboard on demand. No network or persistent storage.
#include <QApplication>
#include <QClipboard>
#include <QLabel>
#include <QTimer>
#include <QWindow>
#include <LayerShellQt/Window>

static QString itemHeader(QString text) {
    if (text.size() > 32768) return {};
    text.replace("\r\n", "\n");
    auto lines = text.section("\n--------", 0, 0).split('\n', Qt::SkipEmptyParts);
    if (lines.size() < 2 || lines.size() > 4 || !text.contains("\n--------")) return {};
    if (lines.first().startsWith("Item Class:") || lines.first().startsWith("Gegenstandsklasse:"))
        lines.removeFirst();
    if (lines.size() < 2 || !(lines.first().startsWith("Rarity: ") ||
                              lines.first().startsWith("Seltenheit: "))) return {};
    for (const auto &line : lines)
        if (line.size() > 80) return {};
    return lines.join('\n');
}

int main(int argc, char **argv) {
    const QString mode = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString();
    if (mode == "--test") {
        return itemHeader("Item Class: Rings\r\nRarity: Rare\r\nAsh\r\nGold Ring\r\n--------\r\nMods")
                    != "Rarity: Rare\nAsh\nGold Ring" ||
               itemHeader("Seltenheit: Normal\nRing\n--------\nMods") != "Seltenheit: Normal\nRing" ||
               !itemHeader("unrelated clipboard data").isEmpty();
    }
    QApplication app(argc, argv);
    if (app.platformName() != "wayland" && mode != "--smoke") {
        qWarning("Run in Plasma Wayland with QT_QPA_PLATFORM=wayland");
        return 2;
    }
    QLabel panel;
    panel.setWindowFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus |
                         Qt::WindowTransparentForInput);
    panel.setTextFormat(Qt::PlainText);
    panel.setWordWrap(true);
    panel.setFixedSize(410, 210);
    panel.setStyleSheet("background:#131921;color:#f3d9a1;border:2px solid #97743e;"
                        "padding:20px;font:17px sans-serif;");
    panel.setText("MrW Linux   /   KDE Wayland\n\nOverlay test");
    panel.winId();
    if (mode != "--smoke") {
        using Layer = LayerShellQt::Window;
        auto *layer = Layer::get(panel.windowHandle());
        if (!layer) return 3;
        layer->setScope("mrw-wayland-probe");
        layer->setLayer(Layer::LayerOverlay);
        layer->setAnchors(Layer::Anchors(Layer::AnchorTop) | Layer::AnchorRight);
        layer->setMargins({0, 48, 36, 0});
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(Layer::KeyboardInteractivityNone);
    }
    panel.show();
    if (mode.isEmpty()) {
        QTimer::singleShot(150, &panel, [&panel] {
            auto header = itemHeader(QApplication::clipboard()->text());
            panel.setText("MrW Linux   /   Item\n\n" + (header.isEmpty()
                ? QString("No English or German item available. Check clipboard access.")
                : header));
        });
    }
    QTimer::singleShot(mode == "--smoke" ? 50 : 6000, &app, &QApplication::quit);
    return app.exec();
}
