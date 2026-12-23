// MG-1456 staged register fix (see the header).
#include "midigenesis/orchestration/register_fix.h"

#include <algorithm>
#include <vector>

#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/register_plan.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/orchestration/reimport_candidate.h"
#include "midigenesis/theory/theory.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::orch {

namespace {

constexpr const char* kBandRule = "lint.band.sustained_overlap";

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

std::optional<std::size_t> trackIndex(const mgl::Document& d, const std::string& name) {
    for (std::size_t i = 0; i < d.tracks.size(); ++i)
        if (d.tracks[i].name == name) return i;
    return std::nullopt;
}

// The pair's band finding (second part from the finding's track, first part from its message).
struct Pair { std::size_t a, b; std::string message; };
std::optional<Pair> bandPair(const mgl::Document& d, const mgl::LintReport& r, const std::optional<Pair>& only = std::nullopt) {
    for (const auto& f : r.findings) {
        if (f.rule != kBandRule) continue;
        const std::string lead = "sustained harmony parts '";
        if (f.message.rfind(lead, 0) != 0) continue;
        const auto end = f.message.find('\'', lead.size());
        if (end == std::string::npos) continue;
        const auto a = trackIndex(d, f.message.substr(lead.size(), end - lead.size()));
        const auto b = trackIndex(d, f.track);
        if (!a || !b) continue;
        Pair p{std::min(*a, *b), std::max(*a, *b), f.message};
        if (only && (only->a != p.a || only->b != p.b)) continue;
        return p;
    }
    return std::nullopt;
}

struct Try { std::size_t track; theory::RegisterBand band; std::string how; };

}  // namespace

std::string StagedRegisterFix::text() const {
    const std::string notice = gen::engineSwapNotice(engineSwaps);
    return "REGISTER of '" + track + "' " + (oldBand ? theory::bandText(*oldBand) : std::string("(none)")) + " -> " +
           theory::bandText(newBand) + " (" + how + ") staged on branch " + branch + "; the current version is unchanged" + (notice.empty() ? "" : ". " + notice);
}

Result<StagedRegisterFix> stageRegisterFix(ws::WorkspaceService& service, std::string_view branch, const ws::Actor& actor) {
    using R = StagedRegisterFix;
    if (actor.kind != ws::ActorKind::User) return fail<R>("orch.fix.not_permitted", "only the person stages a register fix");
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    const auto view = ws::planViewOf(head.value().envelope);
    if (view.state != ws::PlanState::Attached || view.planText.empty())
        return fail<R>("orch.fix.no_plan", "the head of " + std::string(branch) + " has no attached plan; nothing was stored");
    auto parsed = mgl::parseAny(view.planText);
    if (!parsed.ok()) return fail<R>("orch.fix.no_plan", "the attached plan does not parse; nothing was stored");
    const mgl::Document& doc = *parsed.document;
    const auto pair = bandPair(doc, mgl::lintPlan(doc));
    if (!pair) return fail<R>("orch.fix.no_finding", "the plan has no band overlap finding; nothing was stored");

    // Current bands of the two parts (REGISTER as written, else the compiled notes' band).
    const auto planned = mgl::planRegisters(doc);
    auto bandOf = [&](std::size_t t) -> std::optional<theory::RegisterBand> {
        for (const auto& pt : planned.tracks)
            if (pt.track == t) {
                if (pt.current) return theory::RegisterBand{pt.current->low, pt.current->high};
                if (pt.observed.valid()) return theory::RegisterBand{pt.observed.low, pt.observed.high};
            }
        // MG-4278: the planner gives no parts when an engine cannot play its part of this plan; the written band still counts.
        const auto& written = doc.tracks[t];
        if (!written.registerLow || !written.registerHigh) return std::nullopt;
        const auto low = mgl::pitchToMidi(*written.registerLow), high = mgl::pitchToMidi(*written.registerHigh);
        if (!low.ok() || !high.ok() || low.value() > high.value()) return std::nullopt;
        return theory::RegisterBand{low.value(), high.value()};
    };
    std::vector<Try> tries;
    for (std::size_t t : {pair->a, pair->b})
        for (const auto& pt : planned.tracks)
            if (pt.track == t && pt.suggested && pt.changed)
                tries.push_back({t, theory::RegisterBand{pt.suggested->low, pt.suggested->high}, "planner suggestion"});
    for (std::size_t t : {pair->b, pair->a})
        if (const auto cur = bandOf(t))
            for (int shift : {12, -12, 24, -24}) {
                theory::RegisterBand nb{cur->low + shift, cur->high + shift};
                if (nb.low < 0 || nb.high > 127) continue;
                tries.push_back({t, nb, std::string("octave ") + (shift > 0 ? "+" : "") + std::to_string(shift)});
            }

    for (const auto& tr : tries) {
        mgl::Document d = doc;
        d.tracks[tr.track].registerLow = theory::midiPitchName(tr.band.low);
        d.tracks[tr.track].registerHigh = theory::midiPitchName(tr.band.high);
        if (bandPair(d, mgl::lintPlan(d), pair)) continue;
        const auto text = mgl::formatText(d);
        if (!text.ok()) continue;
        // A try that clears the finding: stage it on its own draft branch from the head.
        auto branches = service.branches();
        if (!branches.ok()) return branches.error();
        const std::string name = freeDraftBranchName(branches.value(), std::string(kRegisterFixBranchStem) + d.tracks[tr.track].name);
        auto made = service.createBranch(name, ws::BranchKind::Draft, head.value().revision.id.str(), actor);
        if (!made.ok()) return made.error();
        auto bridge = ws::DocumentBridge::attach(service, name);
        if (!bridge.ok()) return bridge.error();
        ws::CompileRequest req;
        req.source = *text.text;
        req.seed = 1;
        auto start = service.snapshot(name);  // the new branch's head: the same version as the staged-from head
        if (!start.ok()) return start.error();
        req.baseToken = start.value().token.str();
        req.label = "stage register fix for '" + d.tracks[tr.track].name + "'";
        R fix;
        req.engineSwaps = &fix.engineSwaps;
        auto compiled = ws::compilePlan(bridge.value(), req);
        if (!compiled.ok()) return compiled.error();
        fix.track = d.tracks[tr.track].name;
        fix.oldBand = bandOf(tr.track);
        if (!doc.tracks[tr.track].registerLow) fix.oldBand.reset();
        fix.newBand = tr.band;
        fix.finding = pair->message;
        fix.how = tr.how;
        fix.branch = name;
        fix.revision = compiled.value().revision;
        fix.baseRevision = head.value().revision.id;
        return fix;
    }
    return fail<R>("orch.fix.no_band", "no register band clears the overlap of '" + doc.tracks[pair->a].name + "' and '" +
                                           doc.tracks[pair->b].name + "'; nothing was stored");
}

}  // namespace mg::orch
