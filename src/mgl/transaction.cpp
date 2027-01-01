// MGL patch transactions (MG-159). Contract: specs/159-mg-159-mgl-patches/contracts/transaction.md and mgl-ast-v1.md §9.8.
// Copy-then-swap: every operation edits a working copy of the project; the caller's project is replaced only when all
// operations succeed. Regeneration goes through the MG-157 compiler (same engine inputs and seeding).
#include "midigenesis/mgl/transaction.h"

#include <algorithm>
#include <map>
#include <set>
#include <variant>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

struct TxError {
    std::string code;
    std::string message;
    std::string hint;
};

using OpResult = std::optional<TxError>;

TxError err(std::string code, std::string message, std::string hint = {}) { return TxError{std::move(code), std::move(message), std::move(hint)}; }

bool sameTimeMap(const TimeMap& a, const TimeMap& b) {
    if (a.ppq() != b.ppq() || a.tempos().size() != b.tempos().size() || a.meters().size() != b.meters().size()) return false;
    for (std::size_t i = 0; i < a.tempos().size(); ++i)
        if (a.tempos()[i].tick != b.tempos()[i].tick || a.tempos()[i].microsPerQuarter != b.tempos()[i].microsPerQuarter) return false;
    for (std::size_t i = 0; i < a.meters().size(); ++i)
        if (a.meters()[i].bar != b.meters()[i].bar || a.meters()[i].numerator != b.meters()[i].numerator || a.meters()[i].denominator != b.meters()[i].denominator)
            return false;
    return true;
}

OpResult validatePlan(const Document& plan) {
    const auto sem = validateSemantics(plan);
    if (sem.ok()) return std::nullopt;
    for (const auto& d : sem.diagnostics)
        if (d.severity == Severity::Error)
            return err("mgl.tx.invalid_plan", "the edited plan is not valid: [" + d.code + "] " + d.message + (d.path.empty() ? "" : " at " + d.path),
                       "fix the operation's arguments");
    return err("mgl.tx.invalid_plan", "the edited plan is not valid");
}

std::optional<std::size_t> planTrack(const Document& plan, const std::string& name) {
    for (std::size_t i = 0; i < plan.tracks.size(); ++i)
        if (plan.tracks[i].name == name) return i;
    return std::nullopt;
}

Track* scoreTrack(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

// Plan timeline that must agree with the score's time map.
std::variant<MusicalTimeline, TxError> timelineFor(const Project& p) {
    auto tl = buildTimeline(p.plan);
    if (!tl.ok()) return err("mgl.tx.invalid_plan", "the plan timeline is invalid");
    if (!sameTimeMap(tl.timeline->timeMap(), p.score.timeMap))
        return err("mgl.tx.timeline_mismatch", "the plan's PPQ, tempos or meters differ from the composition time map", "recompile the project");
    return *tl.timeline;
}

// `repairs` (MG-1544): what the pad and bass guard of `guard` repaired. `swaps` (MG-4274): the parts another engine wrote.
std::variant<Composition, TxError> freshCompile(const Document& plan, std::uint64_t seed, const gen::PadBassGuard& guard = {},
                                                std::vector<gen::PadBassRepair>* repairs = nullptr, std::vector<gen::EngineSwap>* swaps = nullptr) {
    CompileOptions o;
    o.seed = seed;
    o.guardPadBass = guard.on;
    o.oneNoteRiff = guard.oneNoteRiff;
    auto r = compile(plan, o);
    if (!r.ok()) {
        std::string why;
        for (const auto& d : r.diagnostics)
            if (d.severity == Severity::Error) { why = "[" + d.code + "] " + d.message; break; }
        return err("mgl.tx.compile_failed", "the edited plan does not compile: " + why);
    }
    if (repairs) *repairs = std::move(r.padBassRepairs);
    if (swaps) *swaps = engineSwaps(r);
    return std::move(*r.composition);
}

// MG-160 dry run: when set, generation is replaced by bookkeeping (planned changes) and regions are only checked.
struct DryRun {
    std::vector<PlannedChange>* changes = nullptr;
    std::string opPath;
};

// MG-5404: whether the part of an early first note before `line` lies in a locked section or a locked range of this track. An
// unreadable lock value counts as locked.
bool earlyPartLocked(const Composition& c, const Track& t, const Note& n, Tick line) {
    Note early = n;
    early.duration = line - n.start;
    for (const auto& l : lockedSectionRegions(c))
        if (noteSoundsIn(early, l)) return true;
    const auto locks = regionLocksOf(c);
    if (!locks) return true;
    return std::any_of(locks.value().begin(), locks.value().end(),
                       [&](const RegionLock& l) { return (l.kinds & kRegionNotes) && regionLockCovers(l, t.id) && noteSoundsIn(early, l); });
}

// MG-5404: the bars an operation writes, by its rule. A stored patch without a rule keeps the start tick at both edges.
OwnedBars writtenBars(const Composition& c, const TxOp& op, Tick s0, Tick s1) {
    return op.earlyNotes.value_or(0) >= 1 ? ownedBars(c, s0, s1) : OwnedBars{s0, s1, false, false};
}

// Replaces the unlocked notes of `trackName` that belong to `bars` (MG-5404) with the `fresh` notes that belong there (ends
// clipped to the end of the range). An early first note that sounds in a locked bar before the range stays; a new one starts on the line.
// Locked track or overlapping locked section: refused. Locked notes are kept; fresh notes overlapping a remaining note of the
// same pitch are dropped (MIDI cannot represent them); MG-1643: each dropped note is reported in `dropped` (track, 1-based
// bar and beat, pitch, reason). In a dry run only the checks run and the region is recorded.
OpResult replaceRegion(Composition& c, const std::string& trackName, const OwnedBars& bars, const std::vector<Note>& fresh, const DryRun* dry = nullptr,
                       const std::string& kind = {}, const std::string& section = {}, const std::string& engine = {},
                       std::vector<DroppedNote>* dropped = nullptr) {
    const Tick s0 = bars.begin, s1 = bars.end;
    Track* t = scoreTrack(c, trackName);
    if (!t) return err("mgl.tx.unknown_track", "the composition has no track '" + trackName + "'");
    if (t->locked) return err("mgl.tx.locked_track", "track '" + trackName + "' is locked", "unlock the track first");
    for (const auto& s : c.sections) {
        if (!s.locked) continue;
        const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        if (a < s1 && b > s0) return err("mgl.tx.locked_section", "section '" + s.label + "' overlapping the region is locked", "unlock the section first");
    }
    if (dry) {
        dry->changes->push_back(PlannedChange{kind, "", trackName, section, engine, s0, s1, 0, dry->opPath});
        return std::nullopt;
    }
    std::erase_if(t->notes, [&](const Note& n) {
        return !n.locked && bars.contains(n) && !(bars.earlyForFirst(n) && earlyPartLocked(c, *t, n, s0));
    });
    std::vector<Note> written;
    for (Note n : fresh) {
        if (!bars.contains(n)) continue;
        if (bars.earlyForFirst(n) && earlyPartLocked(c, *t, n, s0)) {
            n.duration = n.end() - s0;
            n.start = s0;
        }
        written.push_back(std::move(n));
    }
    fitBesideKept(written, t->notes, bars);
    std::vector<Note> add;
    for (Note n : written) {
        n.duration = std::min(n.duration, s1 - n.start);
        n.locked = false;
        const bool clash = std::any_of(t->notes.begin(), t->notes.end(), [&](const Note& m) { return m.pitch == n.pitch && m.start < n.end() && n.start < m.end(); }) ||
                           std::any_of(add.begin(), add.end(), [&](const Note& m) { return m.pitch == n.pitch && m.start < n.end() && n.start < m.end(); });
        if (clash) {
            if (dropped) {
                const MusicalPosition at = c.timeMap.positionAt(n.start);
                dropped->push_back(DroppedNote{trackName, at.bar + 1, at.beat + 1, n.pitch, std::string(kDroppedOverlapReason)});
            }
            continue;
        }
        add.push_back(n);
    }
    std::stable_sort(add.begin(), add.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    for (auto& n : add) {
        n.id = c.allocateId();
        t->notes.push_back(n);
    }
    t->sortEvents();
    return std::nullopt;
}

std::vector<Note> notesOf(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return t.notes;
    return {};
}

struct SectionSpan { std::string name; int startBar; int bars; };  // MGL bars
std::vector<SectionSpan> sectionSpans(const Document& d) {
    std::vector<SectionSpan> out;
    int bar = 1;
    for (const auto& s : d.sections) {
        out.push_back({s.name, bar, s.bars});
        bar += s.bars;
    }
    return out;
}

// Engine of a track in a section, or empty; nullopt when the track does not play there (not listed or muted override).
std::optional<std::string> cellEngine(const TrackStmt& t, const std::string& section) {
    if (!t.sections.empty() && std::find(t.sections.begin(), t.sections.end(), section) == t.sections.end()) return std::nullopt;
    for (const auto& o : t.overrides)
        if (o.section == section) {
            if (o.mute) return std::nullopt;
            if (o.engine) return *o.engine;
            if (!o.anchors.empty()) return std::string();  // MG-3812: a melody around the anchors plays there
            if (o.theme) return std::string();  // MG-617: an override THEME replaces the track engine in that section
        }
    return t.engine.value_or("");
}

// MG-617: theme or phrase a track tiles in a section (override THEME, else track THEME), or empty.
std::string cellTheme(const TrackStmt& t, const std::string& section) {
    for (const auto& o : t.overrides)
        if (o.section == section && !o.anchors.empty()) return {};  // MG-3812
        else if (o.section == section && o.theme) return *o.theme;
    return t.theme.value_or("");
}

OpResult replaceMotif(Project& p, const TxOp& op, const DryRun* dry, std::vector<DroppedNote>* dropped = nullptr) {
    auto it = std::find_if(p.plan.themes.begin(), p.plan.themes.end(), [&](const ThemeStmt& t) { return t.name == op.theme; });
    if (it == p.plan.themes.end()) return err("mgl.tx.unknown_theme", "the plan has no theme '" + op.theme + "'");
    it->from.reset();
    it->transforms.clear();
    it->motif = op.motif;
    for (auto& m : it->motif)
        if (m == "R") m = kRest;  // MG-4160: plan text writes a rest as R; both spellings are a rest, stored as r
    it->intervals = op.intervals;
    it->rhythm = op.rhythm;
    if (auto e = validatePlan(p.plan)) return e;
    auto tl = timelineFor(p);
    if (auto* e = std::get_if<TxError>(&tl)) return *e;
    std::variant<Composition, TxError> fresh = Composition{};
    if (!dry) fresh = freshCompile(p.plan, p.score.seed);
    if (auto* e = std::get_if<TxError>(&fresh)) return *e;
    const Composition& f = std::get<Composition>(fresh);
    const auto& timeline = std::get<MusicalTimeline>(tl);
    // MG-164: tracks that play a phrase using the replaced theme are re-tiled as well.
    const MotifResolution resolved = resolveMotifs(p.plan);
    auto usesTheme = [&](const std::string& name) {
        if (name == op.theme) return true;
        auto ph = resolved.phrases.find(name);
        return ph != resolved.phrases.end() &&
               std::any_of(ph->second.recurrences.begin(), ph->second.recurrences.end(), [&](const Recurrence& r) { return r.ref == op.theme; });
    };
    for (const auto& t : p.plan.tracks) {
        const auto spans = sectionSpans(p.plan);
        // MG-617: per section, the theme the cell tiles (override THEME or track THEME) decides whether it is re-tiled.
        if (std::none_of(spans.begin(), spans.end(), [&](const SectionSpan& s) { const auto th = cellTheme(t, s.name); return !th.empty() && usesTheme(th); }))
            continue;
        const auto notes = dry ? std::vector<Note>{} : notesOf(f, t.name);
        for (const auto& s : spans) {
            auto engine = cellEngine(t, s.name);
            if (!engine || !engine->empty()) continue;
            const auto th = cellTheme(t, s.name);
            if (th.empty() || !usesTheme(th)) continue;
            const Tick s0 = timeline.barStart(s.startBar).value(), s1 = timeline.barStart(s.startBar + s.bars).value();
            if (auto e = replaceRegion(p.score, t.name, writtenBars(p.score, op, s0, s1), notes, dry, "retile", s.name, "theme:" + op.theme, dropped)) return e;
        }
    }
    return std::nullopt;
}

OpResult reviseChord(Project& p, const TxOp& op) {
    auto it = std::find_if(p.plan.harmonies.begin(), p.plan.harmonies.end(), [&](const HarmonyStmt& h) { return h.name == op.harmony; });
    if (it == p.plan.harmonies.end()) return err("mgl.tx.unknown_harmony", "the plan has no harmony '" + op.harmony + "'");
    if (op.chords.empty()) return err("mgl.tx.argument", "revise_chord needs at least one chord");
    // A LOCK BARS range in the plan protects the harmony bar itself, even where no section realises the harmony
    // (so no locked chord event exists in the score).
    if (std::any_of(it->locks.begin(), it->locks.end(), [&](const LockRange& l) { return op.bar >= l.from && op.bar <= l.to; }))
        return err("mgl.tx.locked_chord", "harmony '" + op.harmony + "' bar " + std::to_string(op.bar) + " is locked in the plan", "keep the locked chord or unlock it");
    // locate the expanded bar among the top-level bars; bars inside repeat groups are not individually revisable
    int expanded = 0;
    HarmonyBar* target = nullptr;
    bool inGroup = false;
    for (auto& b : it->bars) {
        if (!b.isGroup()) {
            if (++expanded == op.bar) { target = &b; break; }
            continue;
        }
        HarmonyStmt probe;
        probe.bars = {b};
        const int n = static_cast<int>(expandHarmonyBars(probe).size());
        if (op.bar > expanded && op.bar <= expanded + n) { inGroup = true; break; }
        expanded += n;
    }
    if (!target)
        return err("mgl.tx.bar_range", inGroup ? "harmony bar " + std::to_string(op.bar) + " lies inside a repeat group" : "harmony '" + op.harmony + "' has no bar " + std::to_string(op.bar),
                   "revise a bar outside repeat groups (1-based over the expanded progression)");
    target->chords = op.chords;
    if (auto e = validatePlan(p.plan)) return e;
    auto tl = timelineFor(p);
    if (auto* e = std::get_if<TxError>(&tl)) return *e;
    auto real = realizeHarmony(p.plan, std::get<MusicalTimeline>(tl));
    if (!real.ok()) {
        for (const auto& d : real.diagnostics)
            if (d.severity == Severity::Error) return err("mgl.tx.invalid_plan", "the revised harmony cannot be realized: [" + d.code + "] " + d.message);
    }
    if (auto st = applyHarmony(p.score, toChordEvents(real)); !st.ok())
        return err("mgl.tx.locked_chord", st.error().message, "keep the locked chord or unlock it");
    return std::nullopt;
}

// MG-1518: a song from before VOICING was heard has chords without it. The bars that are made again follow it, the others do not.
Diagnostic voicingRegionNote(const std::string& track) {
    Diagnostic d;
    d.severity = Severity::Note;
    d.code = "mgl.tx.voicing_region";
    d.message = "VOICING now shapes the chords of the bars made again in track '" + track + "'; the rest of the song keeps its old chords";
    d.hint = "compile the whole plan again to give every bar the new chords";
    return d;
}

bool namesVoicing(const Document& plan, const std::string& section) {
    for (const auto& s : plan.sections)
        if (s.name == section)
            for (const auto& h : plan.harmonies)
                if (h.voicing && h.name == s.harmony.value_or("main")) return true;
    return false;
}

// MG-1544: the pad and bass guard on the notes written by one regenerate_phrase (ids from `firstNew` on), heard with the
// notes of the track that stay. A changed note keeps its place; a split one gets an id of its own.
void guardWrittenNotes(Project& p, const TrackStmt& t, StableId firstNew, int fromBar, int toBar, const gen::PadBassGuard& guard,
                       std::vector<gen::PadBassRepair>& repairs) {
    Track& track = *scoreTrack(p.score, t.name);
    if (!guard.covers(track.role)) return;
    std::vector<Note> open, fixed;
    for (const auto& n : track.notes) (n.id >= firstNew ? open : fixed).push_back(n);
    auto named = theory::findInstrument(t.instrument.value_or(""));
    const theory::InstrumentProfile range = named.ok() ? named.value() : theory::defaultInstrumentFor(track.role);
    gen::PadBassTrack line{t.name, track.role, range.low, range.high, {}};
    if (t.registerLow && t.registerHigh)
        if (auto lo = pitchToMidi(*t.registerLow), hi = pitchToMidi(*t.registerHigh); lo.ok() && hi.ok()) { line.low = lo.value(); line.high = hi.value(); }
    int start = 0;
    for (const auto& s : sectionSpans(p.plan)) {
        const int from = std::max(s.startBar, fromBar), to = std::min(s.startBar + s.bars - 1, toBar);
        if (const auto engine = cellEngine(t, s.name); from <= to && engine)
            line.spans.push_back({s.name, *engine, p.score.sections[static_cast<std::size_t>(start)].startBar + from - s.startBar, to - from + 1});
        ++start;
    }
    std::vector<gen::PadBassRepair> found;
    open = gen::guardPadBassTrack(std::move(open), fixed, gen::contextFromComposition(p.score), line, gen::GeneratorRegistry::builtin(), found);
    if (found.empty()) return;
    std::set<StableId> seen;
    for (auto& n : open)
        if (!seen.insert(n.id).second) n.id = p.score.allocateId();
    track.notes = std::move(fixed);
    track.notes.insert(track.notes.end(), open.begin(), open.end());
    track.sortEvents();
    for (auto& r : found) {
        const auto same = std::find_if(repairs.begin(), repairs.end(), [&](const gen::PadBassRepair& x) { return x.track == r.track && x.section == r.section; });
        if (same == repairs.end()) repairs.push_back(std::move(r));
        else {
            same->reasons.insert(same->reasons.end(), r.reasons.begin(), r.reasons.end());
            same->left = std::move(r.left);
        }
    }
}

OpResult regeneratePhrase(Project& p, const TxOp& op, const DryRun* dry, std::vector<Diagnostic>& notes, std::vector<gen::PadBassRepair>* repairs,
                          std::vector<gen::EngineSwap>* swaps, std::vector<DroppedNote>* dropped = nullptr) {
    auto ti = planTrack(p.plan, op.track);
    if (!ti || !scoreTrack(p.score, op.track)) return err("mgl.tx.unknown_track", "the project has no track '" + op.track + "'");
    if (!op.seed) return err("mgl.tx.argument", "regenerate_phrase needs an explicit seed");
    const TrackStmt& t = p.plan.tracks[*ti];
    auto tl = timelineFor(p);
    if (auto* e = std::get_if<TxError>(&tl)) return *e;
    const auto& timeline = std::get<MusicalTimeline>(tl);
    const auto spans = sectionSpans(p.plan);
    int fromBar = 0, toBar = 0;
    if (op.section) {
        auto s = std::find_if(spans.begin(), spans.end(), [&](const SectionSpan& x) { return x.name == *op.section; });
        if (s == spans.end()) return err("mgl.tx.unknown_section", "the plan has no section '" + *op.section + "'");
        fromBar = s->startBar;
        toBar = s->startBar + s->bars - 1;
    } else {
        if (!op.from || !op.to || *op.from < 1 || *op.to < *op.from) return err("mgl.tx.argument", "regenerate_phrase needs a section or bars from..to (1 <= from <= to)");
        fromBar = *op.from;
        toBar = *op.to;
    }
    std::string firstEngine, firstSection;
    bool voicing = false;
    for (int bar = fromBar; bar <= toBar; ++bar) {
        auto s = std::find_if(spans.begin(), spans.end(), [&](const SectionSpan& x) { return bar >= x.startBar && bar < x.startBar + x.bars; });
        if (s == spans.end()) return err("mgl.tx.inactive_section", "bar " + std::to_string(bar) + " lies outside the plan's sections");
        auto engine = cellEngine(t, s->name);
        if (!engine) return err("mgl.tx.inactive_section", "track '" + t.name + "' does not play in section '" + s->name + "'", "regenerate a section the track plays in");
        if (engine->empty()) return err("mgl.tx.no_engine", "track '" + t.name + "' has no engine in section '" + s->name + "'", "set an ENGINE first (adjust_track)");
        if (firstEngine.empty()) { firstEngine = *engine; firstSection = s->name; }
        voicing = voicing || namesVoicing(p.plan, s->name);
    }
    const Tick s0 = timeline.barStart(fromBar).value(), s1 = timeline.barStart(toBar + 1).value();
    voicing = voicing && followsVoicing(scoreTrack(p.score, op.track)->role) && !p.score.metadata.count(kVoicingMetadataKey);
    const OwnedBars owned = writtenBars(p.score, op, s0, s1);
    if (dry) {
        if (voicing) notes.push_back(voicingRegionNote(t.name));
        return replaceRegion(p.score, t.name, owned, {}, dry, "regenerate", op.section ? *op.section : firstSection, firstEngine);
    }
    const gen::PadBassGuard guard = gen::padBassGuardOf(p.score);  // MG-1544
    std::vector<gen::PadBassRepair> made1;
    std::vector<gen::EngineSwap> swapped;
    auto fresh = freshCompile(p.plan, *op.seed, guard, &made1, &swapped);
    if (auto* e = std::get_if<TxError>(&fresh)) return *e;
    const Composition& made = std::get<Composition>(fresh);
    if (voicing && made.metadata.count(kVoicingMetadataKey)) notes.push_back(voicingRegionNote(t.name));
    const StableId firstNew = p.score.nextId;
    if (auto e = replaceRegion(p.score, t.name, owned, notesOf(made, t.name), nullptr, {}, {}, {}, dropped)) return e;
    if (swaps) gen::writeOverEngineSwaps(*swaps, t.name, fromBar, toBar, swapped);  // MG-4274: only the bars written here
    if (guard.on) {
        std::erase_if(made1, [&](const gen::PadBassRepair& r) {  // only the repairs of the bars that were written
            const Tick a = p.score.timeMap.barToTick(r.startBar), b = p.score.timeMap.barToTick(r.startBar + r.bars);
            return r.track != t.name || a >= s1 || b <= s0;
        });
        guardWrittenNotes(p, t, firstNew, fromBar, toBar, guard, made1);
        if (repairs) repairs->insert(repairs->end(), made1.begin(), made1.end());
    }
    // MG-2232: these bars were now asked from the engines of the plan (the receipt names another one that played).
    const Track& written = *scoreTrack(p.score, op.track);
    std::vector<EngineBars> now;
    for (const EngineBars& b : plannedEngineBars(p.plan, t.name))
        if (b.from <= toBar && b.to >= fromBar) now.push_back({b.engine, std::max(b.from, fromBar), std::min(b.to, toBar)});
    if (const auto bars = engineBars(p.plan, p.score, written)) setEngineBars(p.plan, p.score, written, overlayEngineBars(*bars, fromBar, toBar, now));
    return std::nullopt;
}

// MG-1981: the plan's INSTRUMENT follows a program change, so the plan never names an instrument the track no longer
// plays. The name becomes the catalogue instrument of the compiled role with the new program (the lookup the review and
// the range gate use); with no such instrument the name is removed, and the role is written as ROLE when the track had
// none, so the compiled role stays the same. A track without INSTRUMENT, or one already naming the new program, is kept.
void followProgram(TrackStmt& t, TrackRole role, int program) {
    if (!t.instrument) return;
    if (const auto named = theory::findInstrument(*t.instrument); named.ok() && named.value().program == program) return;
    if (const auto ri = theory::instrumentForTrack(role, program); ri.source == theory::RangeSource::Program && ri.profile) {
        t.instrument = ri.profile->name;
        return;
    }
    if (!t.role) t.role = roleName(role);
    t.instrument.reset();
}

OpResult adjustTrack(Project& p, const TxOp& op) {
    auto ti = planTrack(p.plan, op.track);
    Track* st = scoreTrack(p.score, op.track);
    if (!ti || !st) return err("mgl.tx.unknown_track", "the project has no track '" + op.track + "'");
    if (st->locked) return err("mgl.tx.locked_track", "track '" + op.track + "' is locked", "unlock the track first");
    if (!op.program && !op.channel && !op.engine && !op.mute && !op.transpose && !op.velocityOffset && !op.params)
        return err("mgl.tx.argument", "adjust_track changes nothing");
    TrackStmt& t = p.plan.tracks[*ti];
    if (op.program) {
        if (*op.program < 0 || *op.program > 127) return err("mgl.tx.range", "program " + std::to_string(*op.program) + " is outside 0..127");
        t.program = *op.program;
        chooseSound(p.score, *st, *op.program);  // MG-3552
        followProgram(t, st->role, *op.program);  // MG-1981
    }
    if (op.channel) {
        if (*op.channel < 1 || *op.channel > 16) return err("mgl.tx.range", "channel " + std::to_string(*op.channel) + " is outside 1..16");
        t.channel = *op.channel;
        st->channel = *op.channel - 1;
    }
    if (op.engine) {
        const auto bars = engineBars(p.plan, p.score, *st);  // MG-2232: the notes stay, so the bars keep the engine that was asked for them
        if (op.engine->empty()) t.engine.reset();
        else t.engine = *op.engine;
        st->engine = *op.engine;
        if (bars) setEngineBars(p.plan, p.score, *st, *bars);
    }
    if (op.mute) st->muted = *op.mute;
    if (op.params) t.params = *op.params;  // MG-4160: set by mgl::planFill only
    if (op.transpose) {
        for (const auto& n : st->notes)
            if (!n.locked && (n.pitch + *op.transpose < 0 || n.pitch + *op.transpose > 127))
                return err("mgl.tx.range", "transposing by " + std::to_string(*op.transpose) + " moves note " + std::to_string(n.id) + " outside MIDI 0..127");
        for (auto& n : st->notes)
            if (!n.locked) n.pitch += *op.transpose;
        for (std::size_t a = 0; a < st->notes.size(); ++a)
            for (std::size_t b = a + 1; b < st->notes.size(); ++b) {
                const Note& x = st->notes[a];
                const Note& y = st->notes[b];
                if (x.pitch == y.pitch && x.start < y.end() && y.start < x.end())
                    return err("mgl.tx.range", "transposing makes note " + std::to_string(x.id) + " overlap note " + std::to_string(y.id) + " of the same pitch");
            }
    }
    if (op.velocityOffset) {
        if (*op.velocityOffset < -126 || *op.velocityOffset > 126) return err("mgl.tx.range", "velocity offset outside -126..126");
        for (auto& n : st->notes)
            if (!n.locked) n.velocity = std::clamp(n.velocity + *op.velocityOffset, 1, 127);
    }
    st->sortEvents();
    return validatePlan(p.plan);
}

// ---------------- diff ----------------

void diffJson(const Json& a, const Json& b, const std::string& path, std::vector<std::string>& out, bool& truncated) {
    if (out.size() >= 1000) { truncated = true; return; }
    if (a.type() != b.type()) { out.push_back(path.empty() ? "/" : path); return; }
    if (a.isObject()) {
        std::set<std::string> keys;
        for (const auto& [k, v] : a.asObject()) keys.insert(k);
        for (const auto& [k, v] : b.asObject()) keys.insert(k);
        for (const auto& k : keys) {
            if (!a.contains(k) || !b.contains(k)) { out.push_back(path + "/" + k); continue; }
            diffJson(a[k], b[k], path + "/" + k, out, truncated);
        }
        return;
    }
    if (a.isArray()) {
        const auto& x = a.asArray();
        const auto& y = b.asArray();
        for (std::size_t i = 0; i < std::max(x.size(), y.size()); ++i) {
            if (i >= x.size() || i >= y.size()) { out.push_back(path + "/" + std::to_string(i)); continue; }
            diffJson(x[i], y[i], path + "/" + std::to_string(i), out, truncated);
        }
        return;
    }
    if (a.dump() != b.dump()) out.push_back(path.empty() ? "/" : path);
}

std::string trackProps(const Track& t) {
    Track copy = t;
    copy.notes.clear();
    Composition c;
    c.tracks.push_back(copy);
    return mg::toJson(c)["tracks"].dump();
}

Diagnostic diagOf(const TxError& e, const std::string& path) {
    Diagnostic d;
    d.code = e.code;
    d.message = e.message;
    d.path = path;
    d.hint = e.hint;
    return d;
}

}  // namespace

std::string txOpName(TxOpKind k) {
    switch (k) {
    case TxOpKind::ReplaceMotif: return "replace_motif";
    case TxOpKind::ReviseChord: return "revise_chord";
    case TxOpKind::RegeneratePhrase: return "regenerate_phrase";
    case TxOpKind::AdjustTrack: return "adjust_track";
    }
    return "adjust_track";
}

std::string revisionOf(const Project& p) {
    const auto id = [&](const Composition& score) { return "r1-" + sha256Hex(dumpCanonical(p.plan) + "\n" + mg::toJson(score).dump()); };
    // MG-1544: the pad and bass guard setting is no content, so requests that carry the id do not change with it.
    if (!gen::padBassGuardOf(p.score).on) return id(p.score);
    Composition score = p.score;
    gen::storePadBassGuard(score, {});
    return id(score);
}

bool ScoreDiff::empty() const {
    return notesAdded.empty() && notesRemoved.empty() && notesModified.empty() && chordsBefore == chordsAfter && chordsChanged.empty() &&
           tracksChanged.empty() && sectionsChanged.empty() && planPaths.empty();
}

ScoreDiff diffProjects(const Project& before, const Project& after) {
    ScoreDiff d;
    std::map<StableId, const Note*> a, b;
    for (const auto& t : before.score.tracks)
        for (const auto& n : t.notes) a[n.id] = &n;
    for (const auto& t : after.score.tracks)
        for (const auto& n : t.notes) b[n.id] = &n;
    for (const auto& [id, n] : b) {
        auto it = a.find(id);
        if (it == a.end()) d.notesAdded.push_back(id);
        else if (!(*it->second == *n)) d.notesModified.push_back(id);
    }
    for (const auto& [id, n] : a)
        if (!b.count(id)) d.notesRemoved.push_back(id);
    d.chordsBefore = before.score.chords.size();
    d.chordsAfter = after.score.chords.size();
    for (std::size_t i = 0; i < std::max(d.chordsBefore, d.chordsAfter); ++i)
        if (i >= d.chordsBefore || i >= d.chordsAfter || !(before.score.chords[i] == after.score.chords[i])) d.chordsChanged.push_back(i);
    std::map<std::string, std::string> ta, tb;
    for (const auto& t : before.score.tracks) ta[t.name] = trackProps(t);
    for (const auto& t : after.score.tracks) tb[t.name] = trackProps(t);
    std::set<std::string> names;
    for (const auto& [k, v] : ta) names.insert(k);
    for (const auto& [k, v] : tb) names.insert(k);
    for (const auto& n : names)
        if (!ta.count(n) || !tb.count(n) || ta[n] != tb[n]) d.tracksChanged.push_back(n);
    for (std::size_t i = 0; i < std::max(before.score.sections.size(), after.score.sections.size()); ++i) {
        if (i >= before.score.sections.size()) d.sectionsChanged.push_back(after.score.sections[i].label);
        else if (i >= after.score.sections.size() || !(before.score.sections[i] == after.score.sections[i])) d.sectionsChanged.push_back(before.score.sections[i].label);
    }
    diffJson(toJson(before.plan), toJson(after.plan), "", d.planPaths, d.planPathsTruncated);
    return d;
}

namespace {

// Revision and size checks, then every operation in order on `work` (a copy). Returns the first error, if any.
// With `changes` set, runs as a dry run (MG-160): no generation, regions recorded instead. What the person should know besides goes to `notes`.
std::optional<Diagnostic> runOps(const std::string& currentRevision, Project& work, const Transaction& tx, std::vector<PlannedChange>* changes,
                                 std::vector<Diagnostic>& notes, std::vector<gen::PadBassRepair>* repairs = nullptr,
                                 std::vector<gen::EngineSwap>* swaps = nullptr, std::vector<DroppedNote>* dropped = nullptr) {
    if (tx.baseRevision != currentRevision)
        return diagOf(err("mgl.tx.stale_revision", "the patch was prepared against " + tx.baseRevision + " but the project is at " + currentRevision,
                          "reload the project and prepare the patch again"),
                      "");
    if (tx.ops.empty() || tx.ops.size() > kMaxTxOps) return diagOf(err("mgl.tx.argument", "a patch needs 1.." + std::to_string(kMaxTxOps) + " operations"), "/ops");
    if (tx.guardPadBass) gen::storePadBassGuard(work.score, gen::padBassGuardFor(&work.score, tx.guardPadBass, tx.oneNoteRiff));  // MG-1544
    for (std::size_t i = 0; i < tx.ops.size(); ++i) {
        const TxOp& op = tx.ops[i];
        DryRun dry{changes, "/ops/" + std::to_string(i)};
        const DryRun* d = changes ? &dry : nullptr;
        OpResult res;
        switch (op.kind) {
        case TxOpKind::ReplaceMotif: res = replaceMotif(work, op, d, d ? nullptr : dropped); break;
        case TxOpKind::ReviseChord: res = reviseChord(work, op); break;
        case TxOpKind::RegeneratePhrase: res = regeneratePhrase(work, op, d, notes, repairs, swaps, d ? nullptr : dropped); break;
        case TxOpKind::AdjustTrack: res = adjustTrack(work, op); break;
        }
        if (res) {
            TxError e = *res;
            e.message = txOpName(op.kind) + ": " + e.message + " (nothing was changed)";
            return diagOf(e, "/ops/" + std::to_string(i));
        }
    }
    return std::nullopt;
}

}  // namespace

static TxReceipt applyTransactionImpl(Project& p, const Transaction& tx) {
    TxReceipt r;
    r.beforeRevision = revisionOf(p);
    Project work = p;
    if (auto e = runOps(r.beforeRevision, work, tx, nullptr, r.diagnostics, &r.padBassRepairs, &r.engineSwaps, &r.droppedOverlaps)) {
        r.diagnostics = {*e};
        r.padBassRepairs.clear();
        r.engineSwaps.clear();
        r.droppedOverlaps.clear();
        return r;
    }
    r.diff = diffProjects(p, work);
    r.undo = p;
    p = std::move(work);
    r.afterRevision = revisionOf(p);
    r.ok = true;
    return r;
}

static TxReceipt undoTransactionImpl(Project& p, const TxReceipt& applied) {
    TxReceipt r;
    r.beforeRevision = revisionOf(p);
    if (!applied.ok || !applied.undo) {
        r.diagnostics.push_back(diagOf(err("mgl.tx.argument", "the receipt does not belong to an applied transaction"), ""));
        return r;
    }
    if (r.beforeRevision != applied.afterRevision) {
        r.diagnostics.push_back(diagOf(err("mgl.tx.stale_revision", "the project changed after the transaction (expected " + applied.afterRevision + ", found " +
                                                                        r.beforeRevision + ")", "undo later transactions first"),
                                       ""));
        return r;
    }
    r.diff = diffProjects(p, *applied.undo);
    r.undo = p;
    p = *applied.undo;
    r.afterRevision = revisionOf(p);
    r.ok = true;
    return r;
}

// ---------------- JSON ----------------

namespace {

struct Loader {
    std::vector<Diagnostic> ds;
    void fail(const std::string& code, const std::string& message, const std::string& path) {
        Diagnostic d;
        d.code = code;
        d.message = message;
        d.path = path;
        ds.push_back(std::move(d));
    }
    bool closed(const Json& o, const std::set<std::string>& allowed, const std::string& path) {
        bool ok = true;
        for (const auto& [k, v] : o.asObject())
            if (!allowed.count(k)) { fail("mgl.tx.schema.unknown_field", "unknown field '" + k + "'", path + "/" + k); ok = false; }
        return ok;
    }
    std::optional<std::string> str(const Json& o, const char* key, const std::string& path, bool required) {
        if (!o.contains(key)) { if (required) fail("mgl.tx.schema.missing_field", std::string("missing field '") + key + "'", path); return std::nullopt; }
        if (!o[key].isString()) { fail("mgl.tx.schema.type", std::string("'") + key + "' must be a string", path + "/" + key); return std::nullopt; }
        return o[key].asString();
    }
    std::optional<std::int64_t> integer(const Json& o, const char* key, const std::string& path, bool required, std::int64_t lo, std::int64_t hi) {
        if (!o.contains(key)) { if (required) fail("mgl.tx.schema.missing_field", std::string("missing field '") + key + "'", path); return std::nullopt; }
        if (!o[key].isInt() || o[key].asInt() < lo || o[key].asInt() > hi) {
            fail("mgl.tx.schema.type", std::string("'") + key + "' must be an integer in " + std::to_string(lo) + ".." + std::to_string(hi), path + "/" + key);
            return std::nullopt;
        }
        return o[key].asInt();
    }
    std::vector<std::string> strings(const Json& o, const char* key, const std::string& path, bool required) {
        std::vector<std::string> out;
        if (!o.contains(key)) { if (required) fail("mgl.tx.schema.missing_field", std::string("missing field '") + key + "'", path); return out; }
        if (!o[key].isArray() || o[key].size() == 0) { fail("mgl.tx.schema.type", std::string("'") + key + "' must be a non-empty array", path + "/" + key); return out; }
        for (std::size_t i = 0; i < o[key].size(); ++i) {
            const Json& v = o[key].asArray()[i];
            if (!v.isString()) { fail("mgl.tx.schema.type", "items must be strings", path + "/" + key + "/" + std::to_string(i)); continue; }
            out.push_back(v.asString());
        }
        return out;
    }
};

}  // namespace

static TxLoadResult loadTransactionJsonImpl(std::string_view text, std::optional<int> earlyNotesUnnamed) {
    TxLoadResult out;
    Loader L;
    if (text.size() > (1u << 20)) {
        L.fail("mgl.tx.schema.json_parse", "the patch exceeds 1 MiB", "");
        out.diagnostics = L.ds;
        return out;
    }
    auto j = Json::parse(text);
    if (!j.ok()) {
        L.fail("mgl.tx.schema.json_parse", j.error().message, "");
        out.diagnostics = L.ds;
        return out;
    }
    const auto readEarlyNotes = [&](const Json& o, TxOp& op, const std::string& path) {  // MG-5404
        op.earlyNotes = earlyNotesUnnamed;
        if (auto e = L.integer(o, "early_notes", path, false, 0, kEarlyNotesRule)) op.earlyNotes = static_cast<int>(*e);
    };
    const Json& root = j.value();
    if (!root.isObject()) {
        L.fail("mgl.tx.schema.not_object", "a patch is a JSON object", "");
        out.diagnostics = L.ds;
        return out;
    }
    L.closed(root, {"mgl_patch", "base_revision", "ops", "guard_pad_bass", "one_note_riff"}, "");
    if (!root.contains("mgl_patch") || !root["mgl_patch"].isInt() || root["mgl_patch"].asInt() != kPatchFormatVersion)
        L.fail("mgl.tx.schema.version", "mgl_patch must be " + std::to_string(kPatchFormatVersion) + "; got " +  // MG-2695
                   (root.contains("mgl_patch") ? root["mgl_patch"].dump().substr(0, 64) : std::string("missing")), "/mgl_patch");
    Transaction tx;
    if (auto r = L.str(root, "base_revision", "", true)) tx.baseRevision = *r;
    if (root.contains("guard_pad_bass")) {  // MG-1544
        if (root["guard_pad_bass"].isBool()) tx.guardPadBass = root["guard_pad_bass"].asBool();
        else L.fail("mgl.tx.schema.type", "'guard_pad_bass' must be a boolean", "/guard_pad_bass");
    }
    if (root.contains("one_note_riff"))
        for (const auto& name : L.strings(root, "one_note_riff", "", false)) {
            if (auto role = roleFromName(name); role.ok() && tx.guardPadBass.value_or(false)) tx.oneNoteRiff.push_back(role.value());
            else L.fail("mgl.tx.schema.type", "'one_note_riff' is a list of roles and needs 'guard_pad_bass': true", "/one_note_riff");
        }
    if (!root.contains("ops")) L.fail("mgl.tx.schema.missing_field", "missing field 'ops'", "");
    else if (!root["ops"].isArray()) L.fail("mgl.tx.schema.type", "'ops' must be an array", "/ops");
    else if (root["ops"].size() == 0) L.fail("mgl.tx.schema.empty", "'ops' must not be empty", "/ops");
    else if (root["ops"].size() > kMaxTxOps) L.fail("mgl.tx.schema.too_many_ops", "at most " + std::to_string(kMaxTxOps) + " operations", "/ops");
    else {
        const auto& ops = root["ops"].asArray();
        for (std::size_t i = 0; i < ops.size(); ++i) {
            const std::string p = "/ops/" + std::to_string(i);
            const Json& o = ops[i];
            if (!o.isObject()) { L.fail("mgl.tx.schema.type", "an operation is an object", p); continue; }
            auto name = L.str(o, "op", p, true);
            if (!name) continue;
            TxOp op;
            if (*name == "replace_motif") {
                op.kind = TxOpKind::ReplaceMotif;
                L.closed(o, {"op", "theme", "motif", "intervals", "rhythm", "early_notes"}, p);
                readEarlyNotes(o, op, p);
                if (auto t = L.str(o, "theme", p, true)) op.theme = *t;
                if (o.contains("motif") == o.contains("intervals")) L.fail("mgl.tx.schema.missing_field", "give exactly one of 'motif' or 'intervals'", p);
                if (o.contains("motif")) op.motif = L.strings(o, "motif", p, true);
                if (o.contains("intervals")) {
                    const Json& iv = o["intervals"];
                    if (!iv.isObject() || !iv.contains("start") || !iv["start"].isString() || !iv.contains("steps") || !iv["steps"].isArray() || iv["steps"].size() == 0) {
                        L.fail("mgl.tx.schema.type", "'intervals' is {start: pitch, steps: [int | \"r\"]}", p + "/intervals");
                    } else {
                        L.closed(iv, {"start", "steps"}, p + "/intervals");
                        IntervalMotif im;
                        im.start = iv["start"].asString();
                        for (std::size_t k = 0; k < iv["steps"].size(); ++k) {
                            const Json& s = iv["steps"].asArray()[k];
                            if (s.isString() && s.asString() == "r") im.steps.push_back(std::nullopt);
                            else if (s.isInt() && s.asInt() >= -127 && s.asInt() <= 127) im.steps.push_back(static_cast<int>(s.asInt()));
                            else L.fail("mgl.tx.schema.type", "a step is an integer -127..127 or \"r\"", p + "/intervals/steps/" + std::to_string(k));
                        }
                        op.intervals = im;
                    }
                }
                for (const auto& r : L.strings(o, "rhythm", p, true)) {
                    auto d = Duration::parse(r);
                    if (!d.ok()) L.fail("mgl.tx.schema.type", "invalid duration '" + r + "': " + d.error().message, p + "/rhythm");
                    else op.rhythm.push_back(d.value());
                }
            } else if (*name == "revise_chord") {
                op.kind = TxOpKind::ReviseChord;
                L.closed(o, {"op", "harmony", "bar", "chords"}, p);
                if (auto h = L.str(o, "harmony", p, true)) op.harmony = *h;
                if (auto b = L.integer(o, "bar", p, true, 1, 1'000'000)) op.bar = static_cast<int>(*b);
                op.chords = L.strings(o, "chords", p, true);
            } else if (*name == "regenerate_phrase") {
                op.kind = TxOpKind::RegeneratePhrase;
                L.closed(o, {"op", "track", "section", "from", "to", "seed", "early_notes"}, p);
                readEarlyNotes(o, op, p);
                if (auto t = L.str(o, "track", p, true)) op.track = *t;
                op.section = L.str(o, "section", p, false);
                if (auto f = L.integer(o, "from", p, false, 1, 1'000'000)) op.from = static_cast<int>(*f);
                if (auto t = L.integer(o, "to", p, false, 1, 1'000'000)) op.to = static_cast<int>(*t);
                if (op.section && (op.from || op.to)) L.fail("mgl.tx.schema.type", "give either 'section' or 'from'/'to', not both", p);
                if (!op.section && (!op.from || !op.to)) L.fail("mgl.tx.schema.missing_field", "give 'section' or both 'from' and 'to'", p);
                if (auto s = L.integer(o, "seed", p, true, 0, INT64_MAX)) op.seed = static_cast<std::uint64_t>(*s);
            } else if (*name == "adjust_track") {
                op.kind = TxOpKind::AdjustTrack;
                L.closed(o, {"op", "track", "program", "channel", "engine", "mute", "transpose", "velocity_offset"}, p);
                if (auto t = L.str(o, "track", p, true)) op.track = *t;
                if (auto v = L.integer(o, "program", p, false, 0, 127)) op.program = static_cast<int>(*v);
                if (auto v = L.integer(o, "channel", p, false, 1, 16)) op.channel = static_cast<int>(*v);
                op.engine = L.str(o, "engine", p, false);
                if (o.contains("mute")) {
                    if (o["mute"].isBool()) op.mute = o["mute"].asBool();
                    else L.fail("mgl.tx.schema.type", "'mute' must be a boolean", p + "/mute");
                }
                if (auto v = L.integer(o, "transpose", p, false, -127, 127)) op.transpose = static_cast<int>(*v);
                if (auto v = L.integer(o, "velocity_offset", p, false, -126, 126)) op.velocityOffset = static_cast<int>(*v);
                if (!o.contains("program") && !o.contains("channel") && !o.contains("engine") && !o.contains("mute") && !o.contains("transpose") &&
                    !o.contains("velocity_offset"))
                    L.fail("mgl.tx.schema.missing_field", "adjust_track needs at least one property", p);
            } else {
                L.fail("mgl.tx.schema.unknown_field", "unknown operation '" + *name + "'", p + "/op");
                continue;
            }
            tx.ops.push_back(std::move(op));
        }
    }
    out.diagnostics = L.ds;
    if (L.ds.empty()) out.transaction = std::move(tx);
    return out;
}

Json transactionToJson(const Transaction& tx) {
    Json root = Json::object();
    root["mgl_patch"] = kPatchFormatVersion;
    root["base_revision"] = tx.baseRevision;
    if (tx.guardPadBass) root["guard_pad_bass"] = *tx.guardPadBass;  // MG-1544: written only when set
    if (!tx.oneNoteRiff.empty()) {
        Json riff = Json::array();
        for (auto role : tx.oneNoteRiff) riff.push(Json(roleName(role)));
        root["one_note_riff"] = std::move(riff);
    }
    Json ops = Json::array();
    for (const auto& op : tx.ops) {
        Json o = Json::object();
        o["op"] = txOpName(op.kind);
        auto strings = [](const std::vector<std::string>& v) {
            Json a = Json::array();
            for (const auto& s : v) a.push(Json(s));
            return a;
        };
        switch (op.kind) {
        case TxOpKind::ReplaceMotif: {
            o["theme"] = op.theme;
            if (op.intervals) {
                Json iv = Json::object();
                iv["start"] = op.intervals->start;
                Json steps = Json::array();
                for (const auto& s : op.intervals->steps) steps.push(s ? Json(*s) : Json("r"));
                iv["steps"] = steps;
                o["intervals"] = iv;
            } else {
                o["motif"] = strings(op.motif);
            }
            Json r = Json::array();
            for (const auto& d : op.rhythm) r.push(Json(d.toString()));
            o["rhythm"] = r;
            if (op.earlyNotes) o["early_notes"] = *op.earlyNotes;
            break;
        }
        case TxOpKind::ReviseChord:
            o["harmony"] = op.harmony;
            o["bar"] = op.bar;
            o["chords"] = strings(op.chords);
            break;
        case TxOpKind::RegeneratePhrase:
            o["track"] = op.track;
            if (op.section) o["section"] = *op.section;
            if (op.from) o["from"] = *op.from;
            if (op.to) o["to"] = *op.to;
            if (op.seed) o["seed"] = static_cast<std::int64_t>(*op.seed);
            if (op.earlyNotes) o["early_notes"] = *op.earlyNotes;
            break;
        case TxOpKind::AdjustTrack:
            o["track"] = op.track;
            if (op.program) o["program"] = *op.program;
            if (op.channel) o["channel"] = *op.channel;
            if (op.engine) o["engine"] = *op.engine;
            if (op.mute) o["mute"] = *op.mute;
            if (op.transpose) o["transpose"] = *op.transpose;
            if (op.velocityOffset) o["velocity_offset"] = *op.velocityOffset;
            break;
        }
        ops.push(o);
    }
    root["ops"] = ops;
    return root;
}

static PreviewReport previewTransactionImpl(const Project& project, const Transaction& tx, const PreviewOptions&) {
    PreviewReport rep;
    rep.revision = revisionOf(project);
    Project work = project;
    if (auto e = runOps(rep.revision, work, tx, &rep.changes, rep.diagnostics)) {
        rep.diagnostics = {*e};
        rep.changes.clear();
        return rep;
    }
    const ScoreDiff d = diffProjects(project, work);
    rep.planPaths = d.planPaths;
    if (!d.chordsChanged.empty()) rep.changes.push_back(PlannedChange{"chords", "changed", "", "", "", 0, 0, d.chordsChanged.size(), "/harmonies"});
    for (const auto& name : d.tracksChanged) rep.changes.push_back(PlannedChange{"track", "changed", name, "", "", 0, 0, 0, ""});
    if (!d.notesModified.empty()) rep.changes.push_back(PlannedChange{"notes", "changed", "", "", "", 0, 0, d.notesModified.size(), ""});
    rep.ok = true;
    return rep;
}

// MG-166: results of the public entry points carry bounded, sanitized diagnostics.
TxLoadResult loadTransactionJson(std::string_view text) {
    TxLoadResult r = loadTransactionJsonImpl(text, kEarlyNotesRule);
    boundDiagnostics(r.diagnostics);
    return r;
}

TxLoadResult loadRecordedTransactionJson(std::string_view text) {
    TxLoadResult r = loadTransactionJsonImpl(text, std::nullopt);
    boundDiagnostics(r.diagnostics);
    return r;
}

TxReceipt applyTransaction(Project& p, const Transaction& tx) {
    TxReceipt r = applyTransactionImpl(p, tx);
    boundDiagnostics(r.diagnostics);
    return r;
}

TxReceipt undoTransaction(Project& p, const TxReceipt& applied) {
    TxReceipt r = undoTransactionImpl(p, applied);
    boundDiagnostics(r.diagnostics);
    return r;
}

PreviewReport previewTransaction(const Project& project, const Transaction& tx, const PreviewOptions& options) {
    PreviewReport r = previewTransactionImpl(project, tx, options);
    boundDiagnostics(r.diagnostics);
    return r;
}

}  // namespace mg::mgl