#ifndef LABA4_PPMWRITER_H
#define LABA4_PPMWRITER_H

#include <string>

#include "core/VirtualGrid.h"

class PpmWriter {
public:
    static bool WriteGrayscale(const std::string& path, const VirtualGrid& grid, int scale);
};

#endif
