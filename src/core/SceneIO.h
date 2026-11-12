#ifndef CLIPPING_SCENEIO_H
#define CLIPPING_SCENEIO_H

#include <string>

#include "core/Scene.h"

namespace clip {

class SceneIO {
public:
    static bool Load(const std::string& path, Scene& scene, std::string& error);
    static bool Save(const std::string& path, const Scene& scene, std::string& error);
};

}

#endif
