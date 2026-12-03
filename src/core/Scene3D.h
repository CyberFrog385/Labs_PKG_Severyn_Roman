#ifndef LABA6_SCENE3D_H
#define LABA6_SCENE3D_H

#include <cstdint>

#include "core/DetailGenerator.h"
#include "core/Mesh.h"

namespace lab {

class Scene3D {
public:
    Scene3D();

    void Regenerate(std::uint32_t seed);
    Mesh& Model() { return model_; }
    const Mesh& Model() const { return model_; }
    const DetailParams& Parameters() const { return params_; }

private:
    DetailParams params_;
    Mesh model_;
};

}

#endif
