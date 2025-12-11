#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Устанавливаем информацию о приложении
    app.setApplicationName("Заметки");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("NotesApp");
    
    MainWindow window;
    window.show();
    
    return app.exec();
}
