#include <QApplication>
#include <QDebug>
#include <QStringList>
#include <QTimer>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    const QStringList args = QCoreApplication::arguments();

    // Демонстрационный прогон: печатает [BLOCK]/[HOTKEY]/[FILTER] и завершает работу.
    if (args.contains(QStringLiteral("--auto-demo"))) {
        QTimer::singleShot(0, &window, [&window]() {
            window.runDemo();
        });
        QTimer::singleShot(800, qApp, &QCoreApplication::quit);
    }

    // Снимок окна для отчёта: --screenshot <файл>.
    const int screenshotIndex = args.indexOf(QStringLiteral("--screenshot"));
    if (screenshotIndex != -1 && screenshotIndex + 1 < args.size()) {
        const QString path = args.at(screenshotIndex + 1);
        QTimer::singleShot(300, &window, [&window, path]() {
            const bool saved = window.grab().save(path);
            qInfo() << "Screenshot" << path << (saved ? "saved" : "failed");
            QCoreApplication::quit();
        });
    }

    // Цикл событий обязателен: именно он доставляет события фильтрам,
    // event() и обработчикам, и выполняет хоткеи.
    return app.exec();
}
