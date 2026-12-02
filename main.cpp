#include <QApplication>
#include "mainwindow.h"
#include <ctime>
#include <cstdlib>

int main(int argc, char *argv[]) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}