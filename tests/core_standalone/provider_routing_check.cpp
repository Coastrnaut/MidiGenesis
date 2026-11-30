// MG-483 Qt-free check (extended by MG-484): provider profiles link and run against mg_core alone (built and run
// in every preset, including the core-only one). Mock providers only; never a real model.
#include <cstdio>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/provider_profile.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
}  // namespace

int main() {
    using namespace mg;
    using namespace mg::ai;

    // MG-483: opaque, deterministic, nonsecret profiles and actionable missing references.
    auto local = makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", ProfileCapabilities{});
    check(local.ok(), "local profile");
    if (!local.ok()) return 1;
    check(local.value().id.rfind("pp_", 0) == 0 && local.value().id.size() == 19, "id format");
    check(local.value().id == deriveProfileId(ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "qwen/qwen3.8-27b"), "id deterministic");
    check(!makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "sk-ant-api03-FAKEFAKEFAKE-check-0000000000000000", {}).ok(),
          "secret refused");
    ProviderProfileRegistry reg;
    auto claude = makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "claude-opus-5-5", {}).value();
    const auto res = resolveReferences({referenceTo(local.value()), referenceTo(claude)}, reg);
    check(res.missing.size() == 2 && res.missing[0].message.find("Provider studio") != std::string::npos, "missing references actionable");
    check(reg.add(local.value()).ok(), "registry add");

    if (failures) return 1;
    std::printf("provider_routing_check: OK\n");
    return 0;
}
