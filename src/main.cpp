#include "MarkdownEditor.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Set global stylesheet to match Python behavior
    app.setStyleSheet("QWidget { font-size: 14px; }");

    MarkdownEditor win;
    win.show();

    return app.exec();
}