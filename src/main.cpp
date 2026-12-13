#include "main_window.hpp"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("Kioku"));
    QCoreApplication::setApplicationName(QStringLiteral("Kioku"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0"));

    MainWindow window;
    window.show();

    return app.exec();
}
