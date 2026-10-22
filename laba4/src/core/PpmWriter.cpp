#include "core/PpmWriter.h"

#include <algorithm>
#include <cmath>
#include <fstream>

bool PpmWriter::WriteGrayscale(const std::string& path, const VirtualGrid& grid, int scale) {
    const int cellScale = std::max(1, scale);
    const int width = grid.Width() * cellScale;
    const int height = grid.Height() * cellScale;

    std::ofstream output(path.c_str(), std::ios::binary);
    if (!output) {
        return false;
    }

    output << "P6\n" << width << " " << height << "\n255\n";
    for (int gy = grid.Height() - 1; gy >= 0; --gy) {
        for (int py = 0; py < cellScale; ++py) {
            for (int gx = 0; gx < grid.Width(); ++gx) {
                const double intensity = std::max(0.0, std::min(1.0, grid.Cell(gx, gy)));
                const unsigned char tone = static_cast<unsigned char>(
                    std::floor(255.0 * (1.0 - intensity) + 0.5));
                for (int px = 0; px < cellScale; ++px) {
                    output.put(static_cast<char>(tone));
                    output.put(static_cast<char>(tone));
                    output.put(static_cast<char>(tone));
                }
            }
        }
    }

    return output.good();
}
