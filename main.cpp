#include <QApplication>
#include <QIcon>
#include "mainwindow.h"
#include <ctime>
#include <cstdlib>

int main(int argc, char *argv[]) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    QApplication app(argc, argv);
    app.setApplicationName("BSU BASKETBALL");
    app.setWindowIcon(QIcon(":/icon.png"));
    MainWindow w;
    w.show();
    return app.exec();
}
