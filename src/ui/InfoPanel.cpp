#include "ui/InfoPanel.h"

#include <iomanip>
#include <sstream>

#include <FL/Fl.H>

namespace lab {

InfoPanel::InfoPanel(int x, int y, int w, int h)
    : Fl_Box(FL_DOWN_BOX, x, y, w, h, "") {
    align(FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    labelsize(13);
    labelfont(FL_HELVETICA);
}

void InfoPanel::Show(const Scene3D& scene) {
    const Mesh& mesh = scene.Model();
    std::ostringstream text;
    if (scene.Variant() == SCENE_RANDOM_DETAIL) {
        const DetailParams& params = scene.Parameters();
        text << "Случайная деталь\n"
             << "Seed: " << params.seed << "\n"
             << "Зубцов: " << params.teeth << "\n"
             << "Сторон отверстия: " << params.holeSides << "\n"
             << "Высота: " << std::fixed << std::setprecision(2)
             << params.height << "\n"
             << "Скручивание: " << params.twist << " рад\n"
             << "Сужение: " << params.taper << "\n\n";
    } else {
        text << "Объёмная буква С\n"
             << "Профиль вытянут вдоль Z\n\n";
    }
    text << "Вершин: " << mesh.VertexCount() << "\n"
         << "Рёбер: " << mesh.EdgeCount() << "\n"
         << "Треугольников: " << mesh.TriangleCount() << "\n"
         << "Эйлерова характеристика: " << mesh.Euler() << "\n"
         << "Площадь: " << mesh.Area() << "\n"
         << "Объём: " << mesh.Volume();
    copy_label(text.str().c_str());
}

}
