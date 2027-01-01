// Private helpers shared by the MG-206..MG-213 specialist roles. See specialist_util.h.
#include "specialist_util.h"

#include <algorithm>
#include <cctype>

#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch::detail {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

const Section* sectionAtBar(const Composition& c, int bar0) {
    for (const auto& s : c.sections)
        if (bar0 >= s.startBar && bar0 < s.startBar + s.bars) return &s;
    return nullptr;
}

const Section* sectionByLabel(const Composition& c, const std::string& label) {
    for (const auto& s : c.sections)
        if (s.label == label) return &s;
    return nullptr;
}

const Track* trackByName(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

std::vector<PlanSection> planSections(const mgl::Document& d) {
    std::vector<PlanSection> out;
    int bar = 1;
    for (const auto& s : d.sections) {
        out.push_back({s.name, bar, s.bars});
        bar += s.bars;
    }
    return out;
}

const mgl::TrackStmt* planTrack(const mgl::Document& d, const std::string& name) {
    for (const auto& t : d.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

std::optional<std::string> engineIn(const mgl::TrackStmt& t, const std::string& section) {
    if (!t.sections.empty() && std::find(t.sections.begin(), t.sections.end(), section) == t.sections.end()) return std::nullopt;
    for (const auto& o : t.overrides)
        if (o.section == section) {
            if (o.mute) return std::nullopt;
            if (o.engine) return *o.engine;
        }
    return t.engine.value_or("");
}

std::optional<std::pair<int, int>> planRegister(const mgl::TrackStmt& t) {
    if (!t.registerLow || !t.registerHigh) return std::nullopt;
    auto lo = mgl::pitchToMidi(*t.registerLow);
    auto hi = mgl::pitchToMidi(*t.registerHigh);
    if (!lo.ok() || !hi.ok()) return std::nullopt;
    return std::make_pair(lo.value(), hi.value());
}

DryRun dryRun(const mgl::Project& base, mgl::Transaction tx) {
    DryRun out;
    out.project = base;
    tx.baseRevision = mgl::revisionOf(base);
    auto rec = mgl::applyTransaction(out.project, tx);
    if (!rec.ok) {
        out.failure = "MGL refused the transaction";
        if (!rec.diagnostics.empty()) out.failure += ": [" + rec.diagnostics.front().code + "] " + rec.diagnostics.front().message;
        return out;
    }
    out.engineSwaps = std::move(rec.engineSwaps);
    out.locks = lockViolations(base.score, out.project.score);
    if (!out.locks.empty()) {
        out.failure = "the dry run would alter locked material (" + out.locks.front() + ")";
        return out;
    }
    if (auto st = checkHeardAsBefore(base.score, out.project.score); !st.ok()) {  // MG-3561
        out.locks = heardOtherwiseKeys(base.score, out.project.score);
        out.failure = st.error().message;
        return out;
    }
    out.ok = true;
    return out;
}

DryRun planDryRun(const mgl::Project& base, const mgl::Document& plan, std::uint64_t seed) {
    DryRun out;
    out.project = base;
    mgl::CompileOptions o;
    o.seed = seed;
    o.base = &base.score;
    auto c = mgl::compile(plan, o);
    // MG-215: as MG-202 staging does, a plan that changes PPQ, tempo or meter is compiled fresh; the lock invariant
    // below then refuses it if any locked material would be lost.
    if (!c.ok() && std::any_of(c.diagnostics.begin(), c.diagnostics.end(), [](const mgl::Diagnostic& d) { return d.code == "mgl.compile.timeline_mismatch"; })) {
        o.base = nullptr;
        c = mgl::compile(plan, o);
    }
    if (!c.ok()) {
        out.failure = "MGL refused the revised plan";
        for (const auto& d : c.diagnostics)
            if (d.severity == mgl::Severity::Error) {
                out.failure += ": [" + d.code + "] " + d.message;
                break;
            }
        return out;
    }
    out.engineSwaps = mgl::engineSwaps(c);
    out.project.plan = plan;
    out.project.score = std::move(*c.composition);
    keepImportOrigin(out.project.score, base.score);  // MG-4036: also when compiled fresh
    keepSongRights(out.project.score, base.score);  // MG-4351
    out.locks = lockViolations(base.score, out.project.score);
    if (!out.locks.empty()) {
        out.failure = "the dry run would alter locked material (" + out.locks.front() + ")";
        return out;
    }
    if (auto st = checkHeardAsBefore(base.score, out.project.score, ControllerSource::PlanOnly); !st.ok()) {  // MG-3561
        out.locks = heardOtherwiseKeys(base.score, out.project.score);
        out.failure = st.error().message;
        return out;
    }
    out.ok = true;
    return out;
}

std::string providerCommentary(const RoleContext& ctx, const std::string& roleTitle, const Json& brief, Provenance& prov, std::string_view guideRole) {
    if (!ctx.provider) return {};
    ai::StructuredRequest req;
    req.model = ctx.model;
    req.system = roleCommentarySystem(roleTitle, guideRole);
    req.turns = {{"user", brief.dump()}};
    Json schema = Json::object();
    schema["type"] = "object";
    Json props = Json::object();
    Json cs = Json::object();
    cs["type"] = "string";
    cs["maxLength"] = 600;
    props["commentary"] = cs;
    schema["properties"] = props;
    Json reqd = Json::array();
    reqd.push("commentary");
    schema["required"] = reqd;
    schema["additionalProperties"] = false;
    req.outputSchema = schema;
    req.maxTokens = ctx.budget.roleOutputLimit > 0 ? ctx.budget.maxOutputTokens : std::min(ctx.budget.maxOutputTokens, 400);  // MG-1313: a saved role limit replaces the default
    const ProviderAnswer ans = askProvider(*ctx.provider, std::move(req), ctx.budget, prov, ctx.tools.get());
    std::string why, text;
    if (!ans.ok) {
        why = ans.failure;
    } else {
        const Json& t = ans.data["commentary"];
        const std::string s = t.isString() ? t.asString() : std::string();
        const std::string l = lower(s);
        if (s.empty() || s.size() > 600 || !mgl::isValidUtf8(s) ||
            std::any_of(s.begin(), s.end(), [](char ch) { return static_cast<unsigned char>(ch) < 0x20 && ch != '\n'; }))
            why = "invalid commentary";
        else if (l.find("in the style of") != std::string::npos || l.find("sounds like") != std::string::npos)
            why = "commentary references an artist or song";
        else
            text = s;
    }
    if (!why.empty()) {
        prov.source = ProvenanceSource::Offline;
        prov.fallbackReason = why;
    }
    return text;
}

}  // namespace mg::orch::detail
