#ifndef LABA6_INFOPANEL_H
#define LABA6_INFOPANEL_H

#include <FL/Fl_Box.H>

#include "core/DetailGenerator.h"
#include "core/Mesh.h"

namespace lab {

class InfoPanel : public Fl_Box {
public:
    InfoPanel(int x, int y, int w, int h);
    void Show(const DetailParams& params, const Mesh& mesh);
};

}

#endif
