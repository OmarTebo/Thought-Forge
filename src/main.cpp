#include <QApplication>
#include "MarkdownEditor.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("ThoughtForgeApp");
    QApplication::setApplicationName("ThoughtForge");

    app.setStyleSheet("QWidget { font-size: 14px; }");

    MarkdownEditor win;
    win.show();

    return app.exec();
}
