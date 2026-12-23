// MGL preview (MG-160). Contract: specs/160-mg-160-mgl-preview-and-dry-run/contracts/preview.md and mgl-ast-v1.md §9.9.
// Runs only generator-free compiler stages; work is linear in plan size (theme notes are counted arithmetically).
#include "midigenesis/mgl/preview.h"

#include <algorithm>
#include <map>

#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/pickup.h"
#include "midigenesis/mgl/silent_cells.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/theme_follow.h"
#include "midigenesis/mgl/timeline.h"

namespace mg::mgl {
namespace {

void append(std::vector<Diagnostic>& to, const std::vector<Diagnostic>& from) { to.insert(to.end(), from.begin(), from.end()); }
// The semantic stage already reports the channel assignment's warnings (checkArrangement); the arrangement stage repeats
// them, so a warning that the semantic stage gave word for word is not added twice (MG-3546: "with one warning").
void appendChannelStage(std::vector<Diagnostic>& to, const std::vector<Diagnostic>& from, const std::vector<Diagnostic>& semantic) {
    for (const auto& d : from) {
        const bool again = d.severity == Severity::Warning && std::any_of(semantic.begin(), semantic.end(), [&](const Diagnostic& s) {
                               return s.severity == d.severity && s.code == d.code && s.path == d.path && s.message == d.message;
                           });
        if (!again) to.push_back(d);
    }
}

void error(std::vector<Diagnostic>& ds, const std::string& code, const std::string& message, const std::string& path, SourceLocation loc,
           const std::string& hint = {}) {
    Diagnostic d;
    d.code = code;
    d.message = message;
    d.path = path;
    d.location = loc;
    d.hint = hint;
    ds.push_back(std::move(d));
}

bool sameTimeMap(const TimeMap& a, const TimeMap& b) {
    if (a.ppq() != b.ppq() || a.tempos().size() != b.tempos().size() || a.meters().size() != b.meters().size()) return false;
    for (std::size_t i = 0; i < a.tempos().size(); ++i)
        if (a.tempos()[i].tick != b.tempos()[i].tick || a.tempos()[i].microsPerQuarter != b.tempos()[i].microsPerQuarter) return false;
    for (std::size_t i = 0; i < a.meters().size(); ++i)
        if (a.meters()[i].bar != b.meters()[i].bar || a.meters()[i].numerator != b.meters()[i].numerator || a.meters()[i].denominator != b.meters()[i].denominator)
            return false;
    return true;
}

std::string idx(const char* kind, std::size_t i) { return std::string("/") + kind + "/" + std::to_string(i); }

}  // namespace

namespace {
PreviewReport previewCompileImpl(const Document& doc, const PreviewOptions& options) {
    PreviewReport rep;
    auto& ds = rep.diagnostics;
    const gen::GeneratorRegistry& reg = options.registry ? *options.registry : gen::GeneratorRegistry::builtin();
    SemanticOptions so;
    so.registry = &reg;
    auto sem = validateSemantics(doc, so);
    append(ds, sem.diagnostics);
    if (!sem.ok()) return rep;
    auto tlr = buildTimeline(doc);
    append(ds, tlr.diagnostics);
    if (!tlr.ok()) return rep;
    const MusicalTimeline& tl = *tlr.timeline;
    auto arr = compileArrangement(doc, tl);
    appendChannelStage(ds, arr.diagnostics, sem.diagnostics);  // MG-3546: one channel warning, not one per stage
    if (!arr.ok()) return rep;
    const Arrangement& a = *arr.arrangement;
    auto harm = realizeHarmony(doc, tl);
    append(ds, harm.diagnostics);
    if (!harm.ok()) return rep;
    auto motifs = resolveMotifs(doc, {.warnOutOfKey = true});
    append(ds, motifs.diagnostics);
    if (!motifs.ok()) return rep;
    append(ds, themeLoopDiagnostics(doc, a, motifs, tl));  // MG-620: same warning as compile
    append(ds, directiveNoEffectDiagnostics(doc, a, motifs, tl));  // MG-637: same no-effect warnings as compile
    append(ds, pickupDiagnostics(doc, a, motifs, tl));  // MG-831, MG-1478: a silent pickup or upbeat is warned in compile and validation alike
    append(ds, silencedCellDiagnostics(doc, a));  // MG-4183: the same note for a DENSITY 0 engine cell as compile

    // ---- estimate ----
    ResourceEstimate& e = rep.estimate;
    for (const auto& s : doc.sections) e.bars += s.bars;
    e.ticks = a.endTick;
    e.seconds = a.endSeconds;
    if (tl.cueFit()) {  // MG-2339
        rep.cue = *tl.cueFit();
        const TimeMap tm = tl.timeMap();
        int bar = 1;
        for (const auto& sec : doc.sections) {
            auto s0 = tl.barStart(bar), s1 = tl.barStart(bar + std::max(sec.bars, 0));
            if (s0.ok() && s1.ok()) rep.sectionTimes.push_back({sec.name, tm.tickToSeconds(s0.value()), tm.tickToSeconds(s1.value())});
            bar += std::max(sec.bars, 0);
        }
    }
    e.tracks = doc.tracks.size();
    e.sections = doc.sections.size();
    e.chords = harm.spans.size();
    for (const auto& p : doc.patches) {
        e.patchOps += p.ops.size();
        for (const auto& o : p.ops) e.noteOps += o.op == "note" ? 1 : 0;
    }
    const Composition* base = options.base;
    std::vector<bool> retained(doc.tracks.size(), false);
    if (base)
        for (std::size_t i = 0; i < doc.tracks.size(); ++i)
            for (const auto& bt : base->tracks)
                if (bt.name == doc.tracks[i].name && bt.locked) retained[i] = true;
    for (const auto& cell : a.cells) {
        const auto& sec = a.sections[cell.section];
        const TrackStmt& ts = doc.tracks[cell.track];
        if (cell.muted) { ++e.mutedCells; continue; }
        ++e.activeCells;
        PlannedChange ch;
        ch.track = ts.name;
        ch.section = sec.name;
        ch.start = sec.startTick;
        ch.end = sec.endTick;
        ch.path = idx("tracks", cell.track);
        if (!cell.engine.empty()) {
            ++e.engineCells;
            std::size_t beats = 0;
            for (int b = sec.startBar; b < sec.startBar + sec.bars; ++b) {
                auto per = tl.ticksPerBar(b), beat = tl.ticksPerBeat(b);
                if (per.ok() && beat.ok() && beat.value() > 0) beats += static_cast<std::size_t>(per.value() / beat.value());
            }
            e.engineNoteUpperBound += kEngineNotesPerBeatBound * beats;
            ch.kind = "regenerate";
            ch.engine = cell.engine;
        } else if (!cell.theme.empty()) {  // MG-617: override THEME, else track THEME
            ++e.themeCells;
            // A theme or (MG-164) a phrase played by the engine-less track.
            const std::vector<MotifNote>* material = nullptr;
            bool isPhrase = false;
            if (auto m = motifs.motifs.find(cell.theme); m != motifs.motifs.end()) material = &m->second.notes;
            else if (auto ph = motifs.phrases.find(cell.theme); ph != motifs.phrases.end()) { material = &ph->second.notes; isPhrase = true; }
            if (!material) continue;
            std::vector<std::pair<bool, Tick>> items;
            Tick cycle = 0;
            std::size_t perCycle = 0;
            for (const auto& mn : *material) {
                const Rational ticks = mn.length * Rational(4LL * tl.ppq(), 1);
                if (ticks.den != 1 || ticks.num <= 0) {
                    error(ds, "mgl.time.inexact", "theme " + cell.theme + " has a note value that is not a whole number of ticks at PPQ " + std::to_string(tl.ppq()),
                          idx("tracks", cell.track) + "/theme", ts.loc, "raise PPQ (e.g. PPQ 960) or change the theme rhythm");
                    return rep;
                }
                items.emplace_back(mn.pitch.has_value(), ticks.num);
                cycle += ticks.num;
                perCycle += mn.pitch ? 1 : 0;
            }
            if (cycle > 0) {
                const Tick len = sec.endTick - sec.startTick;
                std::size_t count = static_cast<std::size_t>(len / cycle) * perCycle;
                Tick pos = (len / cycle) * cycle;
                for (const auto& [sounding, l] : items) {
                    if (pos >= len) break;
                    count += sounding ? 1 : 0;
                    pos += l;
                }
                e.themeNotes += count;
                ch.count = count;
            }
            ch.kind = "retile";
            ch.engine = (isPhrase ? "phrase:" : "theme:") + cell.theme;
        } else if (!cell.anchors.empty()) {  // MG-3812: at most one note for each beat, and each anchor can cut a beat in two
            ++e.engineCells;
            std::size_t beats = 0;
            for (int b = sec.startBar; b < sec.startBar + sec.bars; ++b) {
                auto per = tl.ticksPerBar(b), beat = tl.ticksPerBeat(b);
                if (per.ok() && beat.ok() && beat.value() > 0) beats += static_cast<std::size_t>(per.value() / beat.value()) + 1;
            }
            e.engineNoteUpperBound += beats + 2 * cell.anchors.size();
            ch.kind = "regenerate";
            ch.engine = "anchored_melody";
        } else {
            continue;
        }
        if (cell.track < retained.size() && retained[cell.track]) continue;
        rep.changes.push_back(std::move(ch));
    }
    e.noteUpperBound = e.engineNoteUpperBound + e.themeNotes + e.noteOps;
    e.withinLimits = e.noteUpperBound <= options.limits.maxNotes;
    if (!e.withinLimits)
        error(ds, "mgl.preview.too_large", "the plan may produce up to " + std::to_string(e.noteUpperBound) + " notes, more than the limit of " +
                                               std::to_string(options.limits.maxNotes), "", doc.loc, "shorten the plan or use fewer or sparser tracks");

    // ---- semantic diff against a base composition (the compile's base rules) ----
    if (base) {
        Composition skeleton = arrangementSkeleton(a, doc, tl);
        if (!sameTimeMap(base->timeMap, skeleton.timeMap)) {
            error(ds, "mgl.compile.timeline_mismatch", "the plan's PPQ, tempo or meter map differs from the base composition's time map", "", doc.loc,
                  "recompile with the composition's PPQ, tempos and meters, or compile without a base");
        } else {
            for (const auto& bs : base->sections) {
                if (!bs.locked) continue;
                const bool kept = std::any_of(skeleton.sections.begin(), skeleton.sections.end(),
                                              [&](const Section& s) { return s.label == bs.label && s.startBar == bs.startBar && s.bars == bs.bars; });
                if (!kept)
                    error(ds, "mgl.compile.locked_section", "locked section '" + bs.label + "' is not reproduced by the plan", "/sections", doc.loc,
                          "keep the section's name, position and length or unlock it");
            }
            Composition chords;
            chords.chords = base->chords;
            if (auto st = applyHarmony(chords, toChordEvents(harm)); !st.ok()) {
                error(ds, "mgl.compile.locked_chord", st.error().message, "/harmonies", doc.loc, "keep the locked chord in the plan or unlock it");
            } else {
                std::size_t changed = 0;
                for (std::size_t i = 0; i < std::max(chords.chords.size(), base->chords.size()); ++i)
                    if (i >= chords.chords.size() || i >= base->chords.size() || !(chords.chords[i] == base->chords[i])) ++changed;
                if (changed > 0) rep.changes.push_back(PlannedChange{"chords", "changed", "", "", "", 0, 0, changed, "/harmonies"});
            }
        }
        for (const auto& bt : base->tracks) {
            auto it = std::find_if(skeleton.tracks.begin(), skeleton.tracks.end(), [&](const Track& t) { return t.name == bt.name; });
            const bool lockedNotes = std::any_of(bt.notes.begin(), bt.notes.end(), [](const Note& n) { return n.locked; });
            if (it == skeleton.tracks.end()) {
                if (bt.locked || lockedNotes)
                    error(ds, "mgl.compile.locked_track", "track '" + bt.name + "' of the base composition is locked or holds locked notes but the plan has no such track",
                          "/tracks", doc.loc, "keep TRACK " + bt.name + " in the plan or unlock it");
                rep.changes.push_back(PlannedChange{"track", "removed", bt.name, "", bt.engine, 0, 0, 0, ""});
                continue;
            }
            const std::size_t ti = static_cast<std::size_t>(it - skeleton.tracks.begin());
            if (bt.locked) {
                rep.changes.push_back(PlannedChange{"retain", "", bt.name, "", bt.engine, 0, 0, bt.notes.size(), idx("tracks", ti)});
                continue;
            }
            if (it->role != bt.role || it->channel != bt.channel || it->program != bt.program || it->engine != bt.engine)
                rep.changes.push_back(PlannedChange{"track", "changed", bt.name, "", it->engine, 0, 0, 0, idx("tracks", ti)});
        }
        for (std::size_t ti = 0; ti < skeleton.tracks.size(); ++ti)
            if (std::none_of(base->tracks.begin(), base->tracks.end(), [&](const Track& t) { return t.name == skeleton.tracks[ti].name; }))
                rep.changes.push_back(PlannedChange{"track", "added", skeleton.tracks[ti].name, "", skeleton.tracks[ti].engine, 0, 0, 0, idx("tracks", ti)});
        for (std::size_t si = 0; si < std::max(skeleton.sections.size(), base->sections.size()); ++si) {
            if (si >= base->sections.size()) {
                rep.changes.push_back(PlannedChange{"section", "added", "", skeleton.sections[si].label, "", 0, 0, 0, idx("sections", si)});
                continue;
            }
            const Section& bs = base->sections[si];
            if (si >= skeleton.sections.size()) {
                rep.changes.push_back(PlannedChange{"section", "removed", "", bs.label, "", 0, 0, 0, ""});
                continue;
            }
            Section ps = skeleton.sections[si];
            ps.locked = bs.locked;
            if (!(ps == bs)) rep.changes.push_back(PlannedChange{"section", "changed", "", ps.label, "", 0, 0, 0, idx("sections", si)});
        }
    }
    rep.ok = !hasErrors(ds);
    return rep;
}
}  // namespace

// MG-166: preview results carry bounded, sanitized diagnostics (stages concatenate their own bounded lists).
PreviewReport previewCompile(const Document& doc, const PreviewOptions& options) {
    PreviewReport r = previewCompileImpl(doc, options);
    locateAtTokens(doc, r.diagnostics);  // MG-881
    boundDiagnostics(r.diagnostics);
    return r;
}

}  // namespace mg::mgl
