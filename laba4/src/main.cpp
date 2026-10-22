#include <FL/Fl.H>

#include "ui/MainWindow.h"

int main(int argc, char** argv) {
    Fl::scheme("gtk+");
    MainWindow window(1240, 820, "Лабораторная работа 4: растровые алгоритмы");
    window.show(argc, argv);
    return Fl::run();
}
