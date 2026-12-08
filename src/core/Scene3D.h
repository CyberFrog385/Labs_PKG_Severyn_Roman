#ifndef LABA6_SCENE3D_H
#define LABA6_SCENE3D_H

#include <cstdint>

#include "core/DetailGenerator.h"
#include "core/Mesh.h"

namespace lab {

enum SceneVariant {
    SCENE_RANDOM_DETAIL,
    SCENE_LETTER_C
};

class Scene3D {
public:
    Scene3D();

    void Regenerate(std::uint32_t seed);
    void SetVariant(SceneVariant variant, std::uint32_t seed);
    SceneVariant Variant() const { return variant_; }
    Mesh& Model() { return model_; }
    const Mesh& Model() const { return model_; }
    const DetailParams& Parameters() const { return params_; }

private:
    SceneVariant variant_;
    DetailParams params_;
    Mesh model_;
};

}

#endif
