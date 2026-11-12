#include <FL/Fl.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/Fl_Window.H>

#include <cstdlib>
#include <string>

#include "ui/MainWindow.h"

int main(int argc, char** argv) {
    if (argc > 2 && std::string(argv[1]) == "--screenshot") {
        clip::MainWindow window(1280, 820);
        window.show();
        if (argc > 3 && argv[3][0] != '\0') {
            window.LoadSceneFile(argv[3]);
        }
        if (argc > 4) {
            window.SelectTab(std::atoi(argv[4]));
        }
        Fl::check();
        Fl_Image_Surface surface(window.w(), window.h(), 1);
        Fl_Surface_Device::push_current(&surface);
        surface.draw(&window);
        Fl_Surface_Device::pop_current();
        Fl_RGB_Image* image = surface.image();
        const int result = fl_write_png(argv[2], image);
        delete image;
        return result == 0 ? 0 : 1;
    }

    clip::MainWindow window(1280, 820);
    window.show(argc, argv);
    if (argc > 1) {
        window.LoadSceneFile(argv[1]);
    }
    return Fl::run();
}
