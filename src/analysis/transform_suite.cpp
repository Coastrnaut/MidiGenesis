// MG-675 (R6-018): planted-transform suite (red-phase stubs).
#include "midigenesis/analysis/transform_suite.h"

#include "midigenesis/core/project.h"

namespace mg::analysis {

const std::vector<PlantTransform>& plantTransforms() {
    static const std::vector<PlantTransform> all = {PlantTransform::Transpose, PlantTransform::ReRhythm,
                                                    PlantTransform::Ornament,  PlantTransform::InnerVoice,
                                                    PlantTransform::Reharmonise, PlantTransform::Fragment,
                                                    PlantTransform::Augment};
    return all;
}

std::string plantTransformName(PlantTransform) { return {}; }
std::optional<PlantTransform> plantTransformFromName(std::string_view) { return std::nullopt; }

Result<PlantResult> plantTransform(const Composition&, const PlantRequest&) {
    return Result<PlantResult>::fail("transform.unimplemented", "red phase");
}

std::vector<std::string> verifyPlanting(const Composition&, const Composition&, const Json&) { return {"red phase"}; }

std::string compositionSha256(const Composition& c) { return sha256Hex(toJson(c).dump()); }

}  // namespace mg::analysis
