#include <FL/Fl.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/Fl_PNG_Image.H>

#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <string>

#include "ui/MainWindow.h"

int main(int argc, char** argv) {
    if (argc > 2 && std::string(argv[1]) == "--screenshot") {
        const std::uint32_t seed = argc > 3
            ? static_cast<std::uint32_t>(std::strtoul(argv[3], 0, 10))
            : static_cast<std::uint32_t>(std::time(0));
        lab::MainWindow window(seed);
        window.show();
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

    lab::MainWindow window;
    window.show(argc, argv);
    return Fl::run();
}
