// MG-3521 and MG-1663: see include/midigenesis/arrange/part_proposals.h.
#include "midigenesis/arrange/part_proposals.h"

#include <algorithm>

#include "midigenesis/arrange/track_ops.h"
#include "midigenesis/core/engine_record.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::arrange {

namespace {

constexpr int kMostSeeds = 20;                  // seeds that are tried for the alternatives
constexpr int kLowestDrum = 27, kHighestDrum = 87;  // the keys of a General MIDI kit

bool isDrums(TrackRole role) { return role == TrackRole::Drums || role == TrackRole::Percussion; }

bool nameTaken(const Composition& song, const std::string& name) {
    return std::any_of(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return t.name == name; });
}

std::string freeName(const Composition& song, TrackRole role) {
    const std::string base = roleName(role);
    std::string name = base;
    for (int n = 2; nameTaken(song, name); ++n) name = base + " " + std::to_string(n);
    return name;
}

std::string unknownEngine(const std::string& engine, TrackRole role, const std::vector<std::string>& usual) {
    std::string choices;
    for (const std::string& id : usual) choices += (choices.empty() ? "" : ", ") + id;
    return "unknown engine '" + engine + "'" + (choices.empty() ? "" : " (the usual ones for the role " + roleName(role) + ": " + choices + ")");
}

// The sound that parts of this role have in the song already, else the usual one.
int programFor(const Composition& song, TrackRole role) {
    if (isDrums(role)) return 0;
    for (const Track& t : song.tracks)
        if (t.role == role) return t.program;
    const theory::InstrumentProfile* tuned = theory::tunedInstrument(theory::tuningOfSong(song), role);
    return tuned ? tuned->program : theory::defaultInstrumentFor(role).program;
}

// The sections to write, in song order. A song without sections is one section over all its bars.
Result<std::vector<Section>> chosenSections(const Composition& song, const std::vector<std::string>& labels) {
    using R = Result<std::vector<Section>>;
    std::vector<Section> all = song.sections;
    if (all.empty()) {
        Section whole;
        whole.label = "whole song";
        whole.bars = song.totalBars();
        if (whole.bars > 0) all.push_back(whole);
    }
    std::stable_sort(all.begin(), all.end(), [](const Section& a, const Section& b) { return a.startBar < b.startBar; });
    if (labels.empty()) return all;
    std::string known;
    for (const Section& s : all) known += (known.empty() ? "" : ", ") + s.label;
    for (const std::string& label : labels)
        if (std::none_of(all.begin(), all.end(), [&](const Section& s) { return s.label == label; }))
            return R::fail("part.unknown_section", "the song has no section '" + label + "' (it has: " + known + ")");
    std::erase_if(all, [&](const Section& s) { return std::find(labels.begin(), labels.end(), s.label) == labels.end(); });
    return all;
}

// Locked sections, and the bars that are locked for this track.
Result<std::vector<RegionLock>> locksOf(const Composition& song, StableId track) {
    using R = Result<std::vector<RegionLock>>;
    auto stored = regionLocksOf(song);
    if (!stored.ok()) return R::fail("regen.locked", "the locked bars of the song cannot be read (" + stored.error().message + ")");
    std::vector<RegionLock> locks = lockedSectionRegions(song);
    for (const RegionLock& lock : stored.value())
        if ((lock.kinds & kRegionNotes) && regionLockCovers(lock, track)) locks.push_back(lock);
    return locks;
}

}  // namespace

Result<NewPart> composeNewPart(const Composition& song, const NewPartRequest& request) {
    using R = Result<NewPart>;
    const gen::GeneratorRegistry& engines = gen::GeneratorRegistry::builtin();
    if (!request.name.empty() && nameTaken(song, request.name)) return R::fail("part.name_taken", "the song already has a part '" + request.name + "'");
    const std::vector<std::string>& usual = gen::fallbackChain(request.role);
    if (request.engine.empty() && usual.empty()) return R::fail("part.unknown_engine", "name an engine: the app has no usual one for the role " + roleName(request.role));
    const std::string engine = request.engine.empty() ? usual.front() : request.engine;
    if (!engines.contains(engine) || !engines.enabled(engine)) return R::fail("part.unknown_engine", unknownEngine(engine, request.role, usual));
    auto sections = chosenSections(song, request.sections);
    if (!sections.ok()) return sections.error();

    NewPart part;
    part.song = song;
    part.engine = engine;
    const int program = programFor(song, request.role);
    auto added = addTrack(part.song, {request.name.empty() ? freeName(song, request.role) : request.name, request.role, program});
    if (!added.ok()) return added.error();
    part.track = added->id;
    if (!added->notice.empty()) part.remarks.push_back(added->notice);
    auto locks = locksOf(song, part.track);
    if (!locks.ok()) return locks.error();

    const theory::InstrumentProfile& range = theory::roleRangeInSong(song, request.role, program);
    const RandomStream random(request.seed);
    edit::RegenReport collisions;  // only counts, not reported
    std::vector<Note> notes;
    std::vector<EngineBars> written;  // MG-2232
    std::vector<gen::PadBassSpan> spans;  // MG-1544
    for (std::size_t i = 0; i < sections->size(); ++i) {
        const Section& section = sections.value()[i];
        gen::StrategyInput in;
        in.ctx = gen::contextFromComposition(song, section.startBar);  // MG-1645: counts the beats as the song does; MG-1663: the key of these bars
        in.role = request.role;
        in.startBar = section.startBar;
        in.bars = section.bars;
        in.low = isDrums(request.role) ? kLowestDrum : range.low;
        in.high = isDrums(request.role) ? kHighestDrum : range.high;
        const gen::SectionRun run = gen::runWithFallback(engines, engine, in, random.substream("part:" + std::to_string(section.startBar)));
        if (run.fallback) part.remarks.push_back(gen::describeFallback(*run.fallback, roleName(request.role), section.label));
        const Tick begin = song.timeMap.barToTick(section.startBar), end = song.timeMap.barToTick(section.startBar + section.bars);
        std::vector<Note> fresh;
        for (Note n : gen::scaleSectionVelocity(run.notes, section.energy)) {
            if (n.start < begin || n.start >= end) continue;
            n.duration = std::min(n.duration, end - n.start);
            const bool locked = std::any_of(locks->begin(), locks->end(), [&](const RegionLock& lock) { return noteSoundsIn(n, lock); });
            if (locked) ++part.leftOutForLocks;
            else fresh.push_back(n);
        }
        const std::size_t before = notes.size();
        for (const Note& n : edit::resolveFreshNotes(notes, std::move(fresh), begin, end, collisions)) notes.push_back(n);
        if (notes.size() == before) continue;
        part.sections.push_back(section.label);
        spans.push_back({section.label, run.fallback ? run.fallback->used : engine, section.startBar, section.bars});
        appendEngineBars(written, {run.fallback ? run.fallback->used : engine, section.startBar + 1, section.startBar + section.bars});
    }
    const gen::PadBassGuard guard = gen::padBassGuardFor(&song, request.guardPadBass, {});  // MG-1544
    if (request.guardPadBass) gen::storePadBassGuard(part.song, guard);
    if (guard.covers(request.role)) {
        std::vector<gen::PadBassRepair> repairs;
        const std::string track = request.name.empty() ? roleName(request.role) : request.name;
        notes = gen::guardPadBassTrack(std::move(notes), {}, gen::contextFromComposition(song), {track, request.role, range.low, range.high, spans}, engines, repairs);
        for (const auto& repair : repairs) part.remarks.push_back(gen::padBassRepairText(repair));
    }
    if (notes.empty())
        return R::fail("part.nothing_written", part.leftOutForLocks > 0 ? "every note would sound in locked bars; unlock them or choose other sections"
                                                                        : "the engine " + engine + " wrote no notes for these sections");
    Track& track = part.song.tracks.back();
    track.engine = engine;
    for (Note& n : notes) n.id = part.song.allocateId();
    track.notes = std::move(notes);
    track.sortEvents();
    // MG-3552: in a song that leaves the sounds to the DAW, the new part does so too.
    if (std::any_of(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return hasOnlyPreviewSound(song, t); })) markPreviewSound(part.song, track);
    // MG-2232: the plan of the song does not know this part, so it gets a record of its own.
    if (song.metadata.count(kPlanCompilerMetadata)) part.song.metadata[engineRecordKey(part.track)] = engineRecordText({false, written});
    part.name = track.name;
    part.notes = static_cast<int>(track.notes.size());

    // Without the new part it must be the song as it was.
    Composition rest = part.song;
    forgetPreviewSound(rest, rest.tracks.back());
    rest.metadata.erase(engineRecordKey(part.track));
    rest.tracks.pop_back();
    rest.nextId = song.nextId;
    gen::storePadBassGuard(rest, gen::padBassGuardOf(song));  // MG-1544: the setting may be stored with the song
    if (projectText(rest) != projectText(song)) return R::fail("part.other_changed", "something outside the new part changed; nothing was kept");
    return part;
}

Result<Alternatives> composeAlternatives(const Composition& song, const AlternativesRequest& request) {
    using R = Result<Alternatives>;
    if (request.count < 1 || request.count > kMostAlternatives)
        return R::fail("part.count", "ask for 1 to " + std::to_string(kMostAlternatives) + " versions");
    if (request.endBar > song.totalBars())
        return R::fail("part.beyond_song", "the song has " + std::to_string(song.totalBars()) + " bars; choose bars inside it");
    edit::RegenSpec spec;
    spec.tracks = {request.track};
    spec.startBar = request.startBar;
    spec.endBar = request.endBar;
    spec.strategy = request.engine;
    spec.guardPadBass = request.guardPadBass;  // MG-1544
    spec.contextAware = request.contextAware;      // MG-3852
    spec.contextSection = request.contextSection;  // MG-3852
    spec.motif = request.motif;                    // MG-4918
    spec.registerLow = request.registerLow;
    spec.registerHigh = request.registerHigh;
    Alternatives out;
    std::vector<edit::ScopedProposal> found;
    const std::string now = edit::canonicalEventHash(song, {request.track});
    bool sameAsNow = false;
    for (int i = 0; i < kMostSeeds && static_cast<int>(found.size()) < request.count; ++i) {
        spec.seed = request.seed + static_cast<std::uint64_t>(i);
        auto made = edit::proposeRegeneration(song, {}, spec);
        if (!made.ok()) return made.error();
        if (made->report.notesAdded == 0) continue;
        if (made->report.eventHash == now) {  // the notes that are there already are no alternative
            sameAsNow = true;
            continue;
        }
        const bool known = std::any_of(found.begin(), found.end(), [&](const edit::ScopedProposal& other) { return edit::inScopeDifference(other, made.value()) == 0; });
        if (known) continue;
        out.versions.push_back({spec.seed, made->result, made->report});
        found.push_back(std::move(made).take());
    }
    if (out.versions.empty())
        return R::fail("part.nothing_written", sameAsNow ? "the engine writes only the notes that these bars have already; choose another engine" : "the engine wrote no notes for these bars");
    if (static_cast<int>(out.versions.size()) < request.count)
        out.remark = "different versions found: " + std::to_string(out.versions.size()) + " of " + std::to_string(request.count) + "; the engine gives the same notes for the other seeds, so choose another engine for more";
    return out;
}

}  // namespace mg::arrange
