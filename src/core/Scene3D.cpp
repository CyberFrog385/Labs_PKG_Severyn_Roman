#include "core/Scene3D.h"

namespace lab {

Scene3D::Scene3D() : params_(), model_() {
    Regenerate(1u);
}

void Scene3D::Regenerate(std::uint32_t seed) {
    params_ = DetailGenerator::MakeParams(seed);
    model_ = DetailGenerator::Build(params_);
}

}
