// MG-736 (R6-177) key-estimate module (stub, test-first: replaced by the implementation).
#include "midigenesis/analysis/key_estimate.h"

namespace mg::analysis {

Result<KeyEstimateResult> estimateKeyWith(const Composition&, const KeyOptions&) {
    return Result<KeyEstimateResult>::fail("key.not_implemented", "not implemented");
}
const std::array<double, 12>& keyProfileValues(KeyProfile, bool) {
    static const std::array<double, 12> z{};
    return z;
}
KeyProfileInfo keyProfileInfo(KeyProfile) { return {}; }
std::string keyModeName(KeyMode) { return {}; }
std::string keyProfileName(KeyProfile) { return {}; }
std::string keyInputName(KeyInput) { return {}; }
Json toJson(const KeyEstimateResult&) { return Json::object(); }
Result<KeyOptions> keyOptionsFromJson(const Json&) { return Result<KeyOptions>::fail("key.not_implemented", "not implemented"); }

}  // namespace mg::analysis
