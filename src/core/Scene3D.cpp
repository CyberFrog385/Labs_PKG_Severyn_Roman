#include "core/Scene3D.h"

#include "core/LetterGenerator.h"

namespace lab {

Scene3D::Scene3D()
    : variant_(SCENE_RANDOM_DETAIL), params_(), model_() {
    Regenerate(1u);
}

void Scene3D::Regenerate(std::uint32_t seed) {
    if (variant_ == SCENE_LETTER_C) {
        model_ = LetterGenerator::Build();
        return;
    }
    params_ = DetailGenerator::MakeParams(seed);
    model_ = DetailGenerator::Build(params_);
}

void Scene3D::SetVariant(SceneVariant variant, std::uint32_t seed) {
    variant_ = variant;
    Regenerate(seed);
}

}
