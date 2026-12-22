// MG-3758: a fill into the next section as one transaction. Contract: specs/3758-mg-3758-transactional-fill/contracts/mgl-fill.md.
#include "midigenesis/mgl/fill.h"

#include <algorithm>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {

Result<FillPlan> planFill(const Project& project, const FillRequest& request) {
    using R = Result<FillPlan>;
    const Document& plan = project.plan;
    int start = 1;
    bool found = false;
    for (const auto& s : plan.sections) {
        if (s.name == request.beforeSection) {
            found = true;
            break;
        }
        start += s.bars;
    }
    if (!found) return R::fail("mgl.fill.unknown_section", "the plan has no section '" + request.beforeSection + "'");
    if (start == 1) return R::fail("mgl.fill.no_bar_before", "section '" + request.beforeSection + "' is the first; there is no bar before it");
    if (request.bars < 1 || request.bars > 4) return R::fail("mgl.fill.bars", "a fill is 1..4 bars, not " + std::to_string(request.bars));
    if (request.bars > start - 1)
        return R::fail("mgl.fill.bars", "only " + std::to_string(start - 1) + " bars come before section '" + request.beforeSection + "'");
    FillPlan out;
    out.fromBar = start - request.bars;
    out.toBar = start - 1;

    const TrackStmt* track = nullptr;
    for (const auto& t : plan.tracks)
        if (t.name == request.track) track = &t;
    if (!track) return R::fail("mgl.fill.unknown_track", "the plan has no track '" + request.track + "'");

    int bar = 1;
    for (const auto& s : plan.sections) {
        const int first = bar, last = bar + s.bars - 1;
        bar += s.bars;
        if (first > out.toBar || last < out.fromBar) continue;
        for (const auto& o : track->overrides)
            if (o.section == s.name && !o.mute && o.engine && *o.engine != request.strategy)
                return R::fail("mgl.fill.section_override", "track '" + request.track + "' uses engine '" + *o.engine + "' in section '" + s.name +
                                                                 "'; the fill would not name the engine that made it");
    }

    auto tl = buildTimeline(plan);
    if (tl.timeline) {
        auto from = tl.timeline->barStart(out.fromBar), to = tl.timeline->barStart(out.toBar);
        auto len = tl.timeline->ticksPerBar(out.toBar);
        if (from.ok() && to.ok() && len.ok()) {
            const Tick t0 = from.value(), t1 = to.value() + len.value();
            for (const auto& t : project.score.tracks) {
                if (t.name != request.track) continue;
                for (const auto& n : t.notes)
                    if (n.locked && n.start < t1 && n.end() > t0) {
                        int lockedBar = out.fromBar;
                        for (int b = out.fromBar; b <= out.toBar; ++b)
                            if (auto s = tl.timeline->barStart(b); s.ok() && s.value() <= n.start) lockedBar = b;
                        return R::fail("mgl.fill.locked", "track '" + request.track + "' has a locked note in bar " + std::to_string(lockedBar) +
                                                              "; unlock it or choose another bar");
                    }
            }
        }
    }

    Transaction& tx = out.transaction;
    tx.baseRevision = revisionOf(project);
    TxOp adjust;
    adjust.kind = TxOpKind::AdjustTrack;
    adjust.track = request.track;
    adjust.engine = request.strategy;
    TxOp regen;
    regen.kind = TxOpKind::RegeneratePhrase;
    regen.track = request.track;
    regen.from = out.fromBar;
    regen.to = out.toBar;
    regen.seed = request.seed;
    TxOp restore;
    restore.kind = TxOpKind::AdjustTrack;
    restore.track = request.track;
    restore.engine = track->engine.value_or(std::string());
    // MG-4160: the fill engine gets only the PARAMs it takes (plus the track-wide ones every engine takes); the restore op
    // gives the part its whole PARAM map back. Before this, a PARAM the fill engine lacked refused the fill at every place.
    if (!track->params.empty()) {
        std::vector<gen::ParamSpec> known;
        if (auto info = gen::GeneratorRegistry::builtin().info(request.strategy); info.ok()) known = info.value().params;
        std::map<std::string, double> kept;
        for (const auto& [name, value] : track->params) {
            const bool takes = name == kDensityModeParam || name == kEnergyEntryParam ||
                               std::any_of(known.begin(), known.end(), [&](const gen::ParamSpec& k) { return k.name == name; });
            if (takes) kept[name] = value;
            else out.paramsLeftOut.push_back(name);
        }
        if (!out.paramsLeftOut.empty()) {
            adjust.params = kept;
            restore.params = track->params;
        }
    }
    tx.ops = {adjust, regen, restore};
    return out;
}

}  // namespace mg::mgl
