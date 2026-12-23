#pragma once
// Private helpers shared by the MG-206..MG-213 specialist roles (not installed, not part of the public API).
// Dry runs apply an MGL transaction to a private copy of a snapshot project, never to the shared state.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"

namespace mg::orch::detail {

std::string lower(std::string s);

// 1-based score bar of a tick.
int barOf(const Composition& c, Tick t);
// Score section containing 0-based score bar, or null.
const Section* sectionAtBar(const Composition& c, int bar0);
const Section* sectionByLabel(const Composition& c, const std::string& label);
const Track* trackByName(const Composition& c, const std::string& name);

struct PlanSection {
    std::string name;
    int startBar = 1;  // MGL bar
    int bars = 0;
};
std::vector<PlanSection> planSections(const mgl::Document& d);
const mgl::TrackStmt* planTrack(const mgl::Document& d, const std::string& name);
// Engine a plan track uses in a section: nullopt when it does not play there, "" when it has no engine.
std::optional<std::string> engineIn(const mgl::TrackStmt& t, const std::string& section);
// MIDI register of a plan track (REGISTER low..high) when set.
std::optional<std::pair<int, int>> planRegister(const mgl::TrackStmt& t);

struct DryRun {
    bool ok = false;
    mgl::Project project;            // result (valid when ok)
    std::vector<std::string> locks;  // lock invariant violations (MG-202); non-empty -> !ok
    std::string failure;             // reason when !ok
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: in the new notes
};
// Applies `tx` (base revision filled from `base`) to a copy of `base` and checks the MG-202 lock invariant.
DryRun dryRun(const mgl::Project& base, mgl::Transaction tx);

// MG-212: compiles a revised plan over `base.score` with `seed` (as MG-202 staging does for a plan revision) into a
// private project and checks the MG-202 lock invariant. A plan that changes PPQ, tempo or meter is compiled fresh
// (no base merge), exactly as MG-202 staging does (MG-215).
DryRun planDryRun(const mgl::Project& base, const mgl::Document& plan, std::uint64_t seed);

// Optional one-call commentary over a symbolic brief (MG-203 policy). Returns the commentary or "" and records a
// fallback reason in `prov` when a consulted provider's answer is unusable. No provider: "" and prov untouched.
// MG-628: the system prompt is the catalogue's role.commentary.system (roleCommentarySystem): v2 with the songwriter
// excerpt of `guideRole` when it has one (the AI song flow specialist stage), else v1, the earlier text byte for byte.
std::string providerCommentary(const RoleContext& ctx, const std::string& roleTitle, const Json& brief, Provenance& prov,
                               std::string_view guideRole = {});

}  // namespace mg::orch::detail
