#include "core/SceneIO.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

namespace clip {

namespace {

bool ReadToken(std::istream& input, std::string& token) {
    while (input >> token) {
        if (!token.empty() && token[0] == '#') {
            std::string rest;
            std::getline(input, rest);
            continue;
        }
        return true;
    }
    return false;
}

bool ParseInt(const std::string& token, int& value) {
    std::istringstream stream(token);
    stream >> value;
    return !stream.fail();
}

bool ParseDouble(const std::string& token, double& value) {
    std::istringstream stream(token);
    stream >> value;
    return !stream.fail();
}

bool ReadInt(std::istream& input, int& value) {
    std::string token;
    if (!ReadToken(input, token)) {
        return false;
    }
    return ParseInt(token, value);
}

bool ReadDouble(std::istream& input, double& value) {
    std::string token;
    if (!ReadToken(input, token)) {
        return false;
    }
    return ParseDouble(token, value);
}

}

bool SceneIO::Load(const std::string& path, Scene& scene, std::string& error) {
    std::ifstream input(path.c_str());
    if (!input) {
        error = "Не удалось открыть файл: " + path;
        return false;
    }

    Scene loaded;
    int segmentCount = 0;
    if (!ReadInt(input, segmentCount) || segmentCount < 0) {
        error = "Ожидалось неотрицательное число отрезков.";
        return false;
    }

    loaded.segments.reserve(static_cast<std::size_t>(segmentCount));
    for (int i = 0; i < segmentCount; ++i) {
        Point a;
        Point b;
        if (!ReadDouble(input, a.x) || !ReadDouble(input, a.y) ||
            !ReadDouble(input, b.x) || !ReadDouble(input, b.y)) {
            error = "Недостаточно координат отрезков.";
            return false;
        }
        loaded.segments.push_back(Segment(a, b));
    }

    if (!ReadDouble(input, loaded.window.xmin) ||
        !ReadDouble(input, loaded.window.ymin) ||
        !ReadDouble(input, loaded.window.xmax) ||
        !ReadDouble(input, loaded.window.ymax)) {
        error = "Не заданы координаты окна Xmin Ymin Xmax Ymax.";
        return false;
    }
    loaded.window = NormalizedRect(loaded.window);

    std::string token;
    if (ReadToken(input, token)) {
        if (token != "p" && token != "P") {
            error = "Неизвестный раздел после окна: " + token;
            return false;
        }

        int polygonCount = 0;
        if (!ReadInt(input, polygonCount) || polygonCount < 0) {
            error = "Ожидалось неотрицательное число многоугольников.";
            return false;
        }

        loaded.polygons.reserve(static_cast<std::size_t>(polygonCount));
        for (int i = 0; i < polygonCount; ++i) {
            int pointCount = 0;
            int holeFlag = 0;
            if (!ReadInt(input, pointCount) || !ReadInt(input, holeFlag)) {
                error = "Ожидалось: количество вершин и признак дыры.";
                return false;
            }
            if (pointCount < 3) {
                error = "В многоугольнике должно быть не меньше трёх вершин.";
                return false;
            }

            Contour contour;
            contour.hole = holeFlag != 0;
            contour.points.reserve(static_cast<std::size_t>(pointCount));
            for (int k = 0; k < pointCount; ++k) {
                Point point;
                if (!ReadDouble(input, point.x) || !ReadDouble(input, point.y)) {
                    error = "Недостаточно координат вершин многоугольника.";
                    return false;
                }
                contour.points.push_back(point);
            }
            loaded.polygons.push_back(contour);
        }
    }

    loaded.sourcePath = path;
    scene = loaded;
    error.clear();
    return true;
}

bool SceneIO::Save(const std::string& path, const Scene& scene, std::string& error) {
    std::ofstream output(path.c_str());
    if (!output) {
        error = "Не удалось создать файл: " + path;
        return false;
    }

    output << std::setprecision(12);
    output << scene.segments.size() << '\n';
    for (std::size_t i = 0; i < scene.segments.size(); ++i) {
        output << scene.segments[i].a.x << ' ' << scene.segments[i].a.y << ' '
               << scene.segments[i].b.x << ' ' << scene.segments[i].b.y << '\n';
    }
    output << scene.window.xmin << ' ' << scene.window.ymin << ' '
           << scene.window.xmax << ' ' << scene.window.ymax << '\n';

    if (!scene.polygons.empty()) {
        output << "p\n";
        output << scene.polygons.size() << '\n';
        for (std::size_t i = 0; i < scene.polygons.size(); ++i) {
            const Contour& contour = scene.polygons[i];
            output << contour.points.size() << ' ' << (contour.hole ? 1 : 0) << '\n';
            for (std::size_t k = 0; k < contour.points.size(); ++k) {
                output << contour.points[k].x << ' ' << contour.points[k].y << ' ';
            }
            output << '\n';
        }
    }

    error.clear();
    return true;
}

}
