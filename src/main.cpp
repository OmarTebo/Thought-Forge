#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("ThoughtForgeApp");
    QApplication::setApplicationName("ThoughtForge");

    app.setStyleSheet("QWidget { font-size: 14px; }");

    MainWindow window;
    window.show();

    return app.exec();
}
