// MG-1056 (Round 8 G3, POP-01): hook candidates and their checks on actual notes. See hook_checks.h.
// Read-only checks, deterministic, offline, Qt-free.
#include "midigenesis/analysis/hook_checks.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>
#include <utility>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

const char* const kSlotEngines[3] = {"motif_repetition", "motif_sequence_up", "phrase_contrasting_period"};

std::pair<int, int> rangeOf(const HookRequest& r) { return {r.low.value_or(kHookDefaultLow), r.high.value_or(kHookDefaultHigh)}; }

Status validate(const HookRequest& r) {
    if (r.count < 1 || r.count > 3) return Status::fail("hooks.count", "the hook count must be 1..3, got " + std::to_string(r.count));
    if (r.bars < 2 || r.bars > 4) return Status::fail("hooks.bars", "the hook length must be 2..4 bars, got " + std::to_string(r.bars));
    if (r.startBar < 0) return Status::fail("hooks.start", "the start bar must be >= 0 (0-based), got " + std::to_string(r.startBar));
    const auto [lo, hi] = rangeOf(r);
    if (lo < 0 || lo > 127 || hi < 0 || hi > 127) return Status::fail("hooks.range", "the declared range must lie in 0..127");
    if (lo > hi) return Status::fail("hooks.range", "the declared range low must not exceed high");
    if (hi - lo < 12 || hi - lo > 36)
        return Status::fail("hooks.range", "the declared range must span 12..36 semitones, got " + std::to_string(hi - lo));
    return okStatus();
}

// A composition holding the hook on track 0 (Lead), only for locating findings on the request's time map.
Composition hookSong(const HookRequest& r, const std::vector<Note>& notes) {
    Composition c;
    c.timeMap = r.ctx.timeMap;
    c.key = r.ctx.key;
    Track t;
    t.id = 1;
    t.name = "Hook";
    t.role = TrackRole::Lead;
    t.notes = notes;
    c.tracks.push_back(std::move(t));
    return c;
}

Finding hookFinding(const std::string& code, FindingSeverity sev, FindingStatus st, std::string requested, std::string actual, FindingLocation loc,
                    std::string message) {
    Finding f;
    f.code = code;
    f.severity = sev;
    f.status = st;
    f.requested = std::move(requested);
    f.actual = std::move(actual);
    f.evidence = "notes";
    f.location = std::move(loc);
    f.message = std::move(message);
    return f;
}

std::vector<int> intervalsOf(const std::vector<Note>& n) {
    std::vector<int> iv;
    for (std::size_t i = 1; i < n.size(); ++i) iv.push_back(n[i].pitch - n[i - 1].pitch);
    return iv;
}

// FR-003a: same count, same onsets and durations relative to the hook start, same interval sequence.
bool identical(const std::vector<Note>& a, const std::vector<Note>& b, Tick hookStart) {
    if (a.size() != b.size() || a.empty()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start - hookStart != b[i].start - hookStart || a[i].duration != b[i].duration) return false;
    return intervalsOf(a) == intervalsOf(b);
}

Json noteJson(const Note& n) {
    return Json(JsonObject{{"start", Json(static_cast<std::int64_t>(n.start))},
                           {"duration", Json(static_cast<std::int64_t>(n.duration))},
                           {"pitch", Json(n.pitch)},
                           {"velocity", Json(n.velocity)}});
}

Json candidateJson(const HookCandidate& c) {
    JsonArray notes, findings;
    for (const auto& n : c.notes) notes.push_back(noteJson(n));
    for (const auto& f : c.findings) findings.push_back(findingJson(f));
    Json o = Json(JsonObject{{"index", Json(c.index)},
                             {"slot", Json(c.slot)},
                             {"attempt", Json(c.attempt)},
                             {"engine", Json(c.engine)},
                             {"seed", Json(static_cast<std::int64_t>(c.seed))},
                             {"valid", Json(c.valid)},
                             {"notes", Json(std::move(notes))},
                             {"findings", Json(std::move(findings))}});
    if (!c.valid) {
        o["rejection_code"] = Json(c.rejectionCode);
        o["rejection"] = Json(c.rejection);
        o["identical_to"] = c.identicalTo >= 0 ? Json(c.identicalTo) : Json();
    }
    return o;
}

}  // namespace

HookCandidate checkHook(std::vector<Note> notes, const HookRequest& r, const std::vector<HookCandidate>& earlier) {
    HookCandidate h;
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    for (std::size_t i = 0; i < notes.size(); ++i)
        if (notes[i].id == 0) notes[i].id = static_cast<StableId>(i + 1);
    const auto [lo, hi] = rangeOf(r);
    const Composition c = hookSong(r, notes);
    const Tick hs = r.ctx.timeMap.barToTick(r.startBar), he = r.ctx.timeMap.barToTick(r.startBar + r.bars);
    const std::string bars = "bars " + std::to_string(r.startBar + 1) + ".." + std::to_string(r.startBar + r.bars);
    auto at = [&](const Note& n) { return locateNotes(c, 0, {n.id}, n.start, n.end()); };
    const FindingLocation whole = locateNotes(c, 0, {}, hs, he);

    // Hard checks, in order: length, too_few, bounds, identical.
    if (notes.empty())
        h.findings.push_back(hookFinding("hook.length", FindingSeverity::Hard, FindingStatus::Violated, bars, "no note", whole, "the hook has no note"));
    for (const auto& n : notes)
        if (n.start < hs || n.end() > he)
            h.findings.push_back(hookFinding("hook.length", FindingSeverity::Hard, FindingStatus::Violated, bars, "[" + std::to_string(n.start) + "," +
                                             std::to_string(n.end()) + ")", at(n), "a note lies outside the hook's " + bars));
    if (notes.size() < 3)
        h.findings.push_back(hookFinding("hook.too_few", FindingSeverity::Hard, FindingStatus::Violated, ">= 3 notes", std::to_string(notes.size()) + " notes",
                                         whole, "the hook has fewer than 3 notes"));
    for (const auto& n : notes)
        if (n.pitch < lo || n.pitch > hi)
            h.findings.push_back(hookFinding("hook.bounds", FindingSeverity::Hard, FindingStatus::Violated, std::to_string(lo) + ".." + std::to_string(hi),
                                             std::to_string(n.pitch), at(n), "a note lies outside the declared range"));
    for (const auto& e : earlier)
        if (identical(notes, e.notes, hs)) {
            Finding f = hookFinding("hook.identical", FindingSeverity::Hard, FindingStatus::Violated, "distinct from earlier candidates",
                                    "identical to candidate " + std::to_string(e.index), whole,
                                    "same onsets, durations and intervals as candidate " + std::to_string(e.index) + " (transposition included)");
            f.extra["identical_to"] = Json(e.index);
            // MG-1056 amendment 001 (CX012-0150): identity is notes-only (onsets, durations, intervals); velocity is not
            // part of it. Say so, and say when the two candidates differ only in velocity (rendered dynamics differ).
            bool velocityDiffers = false;
            for (std::size_t i = 0; i < notes.size(); ++i) velocityDiffers = velocityDiffers || notes[i].velocity != e.notes[i].velocity;
            f.extra["identity"] = Json("notes");
            f.extra["velocity_differs"] = Json(velocityDiffers);
            if (velocityDiffers) f.message += "; velocities differ, and velocity is not part of hook identity";
            h.identicalTo = e.index;
            h.findings.push_back(std::move(f));
            break;
        }

    // Advisory measures (reported, never a reason to reject).
    if (!notes.empty()) {
        Tick first = notes.front().start, last = 0;
        for (const auto& n : notes) last = std::max(last, n.end());
        const Tick span = last - first, barT = r.ctx.timeMap.ticksPerBar(r.startBar), beatT = r.ctx.timeMap.ticksPerBeat(r.startBar);
        const Tick pb = barT > 0 ? span / barT : 0, pbeats = beatT > 0 ? (span - pb * barT) / beatT : 0, rest = span - pb * barT - pbeats * beatT;
        Finding ph = hookFinding("hook.phrase", FindingSeverity::Advisory, FindingStatus::Met, bars,
                                 std::to_string(pb) + " bars " + std::to_string(pbeats) + " beats" + (rest ? " " + std::to_string(rest) + " ticks" : ""),
                                 locateNotes(c, 0, {}, first, last), "phrase length from the first onset to the last note end");
        ph.extra["bars"] = Json(static_cast<std::int64_t>(pb));
        ph.extra["beats"] = Json(static_cast<std::int64_t>(pbeats));
        ph.extra["ticks"] = Json(static_cast<std::int64_t>(span));
        h.findings.push_back(std::move(ph));

        std::vector<Tick> onsets, durs;
        for (const auto& n : notes) {
            onsets.push_back(n.start);
            durs.push_back(n.duration);
        }
        std::sort(durs.begin(), durs.end());
        onsets.erase(std::unique(onsets.begin(), onsets.end()), onsets.end());
        durs.erase(std::unique(durs.begin(), durs.end()), durs.end());
        Finding rh = hookFinding("hook.rhythm", FindingSeverity::Advisory, FindingStatus::Met, "",
                                 std::to_string(onsets.size()) + " onsets, " + std::to_string(durs.size()) + " distinct durations", whole,
                                 "number of onsets and distinct durations");
        rh.extra["onsets"] = Json(static_cast<std::int64_t>(onsets.size()));
        rh.extra["distinct_durations"] = Json(static_cast<std::int64_t>(durs.size()));
        h.findings.push_back(std::move(rh));

        int pmin = 127, pmax = 0, changes = 0, prevSign = 0;
        for (const auto& n : notes) {
            pmin = std::min(pmin, n.pitch);
            pmax = std::max(pmax, n.pitch);
        }
        const std::vector<int> iv = intervalsOf(notes);
        for (int d : iv) {
            if (d == 0) continue;
            const int s = d > 0 ? 1 : -1;
            if (prevSign != 0 && s != prevSign) ++changes;
            prevSign = s;
        }
        Finding co = hookFinding("hook.contour", FindingSeverity::Advisory, FindingStatus::Met, "",
                                 "span " + std::to_string(pmax - pmin) + ", " + std::to_string(changes) + " direction changes", whole,
                                 "pitch span and direction changes of the successive intervals");
        co.extra["span"] = Json(pmax - pmin);
        co.extra["direction_changes"] = Json(changes);
        h.findings.push_back(std::move(co));

        std::map<std::pair<int, int>, int> cells;
        for (std::size_t i = 1; i < iv.size(); ++i) ++cells[{iv[i - 1], iv[i]}];
        const std::size_t total = iv.size() >= 2 ? iv.size() - 1 : 0;
        std::size_t repeated = 0;
        for (std::size_t i = 1; i < iv.size(); ++i) repeated += cells[{iv[i - 1], iv[i]}] > 1 ? 1 : 0;
        const double share = total >= 2 ? static_cast<double>(repeated) / static_cast<double>(total) : 0.0;
        Finding re = hookFinding("hook.repetition", FindingSeverity::Advisory, FindingStatus::Met, "",
                                 std::to_string(total >= 2 ? repeated : 0) + "/" + std::to_string(total) + " interval cells repeated", whole,
                                 "share of interval pairs that occur more than once");
        re.extra["cells"] = Json(static_cast<std::int64_t>(total));
        re.extra["repeated_cells"] = Json(static_cast<std::int64_t>(total >= 2 ? repeated : 0));
        re.extra["share"] = Json(std::round(share * 1e6) / 1e6);
        h.findings.push_back(std::move(re));

        // Strong-beat chord tones (the engines' strong-beat rule; the chord sounding at the onset).
        int strong = 0, tones = 0;
        std::vector<StableId> nonTones;
        Tick ns = 0, ne = 0;
        for (const auto& n : notes) {
            if (!gen::isStrongBeat(r.ctx, n.start)) continue;
            const ChordEvent* ch = r.ctx.chordAt(n.start);
            if (!ch) continue;
            ++strong;
            if (std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), theory::pc(n.pitch)) != ch->pitchClasses.end()) {
                ++tones;
            } else {
                if (nonTones.empty()) ns = n.start;
                ne = std::max(ne, n.end());
                nonTones.push_back(n.id);
            }
        }
        const bool estimable = !r.ctx.chords.empty() && strong > 0;
        Finding sb = hookFinding("hook.strong_beat_chord_tones", FindingSeverity::Advisory, estimable ? FindingStatus::Met : FindingStatus::NotEstimable, "",
                                 estimable ? std::to_string(tones) + "/" + std::to_string(strong) : "no chord at a strong-beat onset",
                                 nonTones.empty() ? whole : locateNotes(c, 0, nonTones, ns, ne),
                                 estimable ? "strong-beat onsets on a chord tone; non-chord tones are located, never altered"
                                           : "not estimable: no chord sounds at a strong-beat onset");
        sb.extra["strong_beats"] = Json(strong);
        sb.extra["chord_tones"] = Json(tones);
        if (!estimable) sb.extra["reason"] = Json(r.ctx.chords.empty() ? "no_chords" : "no_strong_beat_chord");
        h.findings.push_back(std::move(sb));
    }

    h.notes = std::move(notes);
    h.valid = true;
    for (const auto& f : h.findings)
        if (f.severity == FindingSeverity::Hard && f.status == FindingStatus::Violated) {
            h.valid = false;
            h.rejectionCode = f.code;
            h.rejection = f.message;
            break;
        }
    return h;
}

Result<HookSet> generateHooks(const HookRequest& r) {
    if (auto v = validate(r); !v.ok()) return v.error();
    HookSet set;
    set.requested = r.count;
    std::tie(set.low, set.high) = rangeOf(r);
    const auto& reg = gen::GeneratorRegistry::builtin();
    for (int slot = 0; slot < r.count; ++slot) {
        for (int attempt = 0; attempt <= kHookExtraAttempts; ++attempt) {
            const std::uint64_t seed = r.seed + 1000u * static_cast<std::uint64_t>(slot) + static_cast<std::uint64_t>(attempt);
            gen::StrategyInput in;
            in.ctx = r.ctx;
            in.role = TrackRole::Lead;
            in.startBar = r.startBar;
            in.bars = r.bars;
            in.low = set.low;
            in.high = set.high;
            auto out = reg.run(kSlotEngines[slot], in, RandomStream(seed));
            HookCandidate h;
            if (out.ok()) {
                h = checkHook(out.value(), r, set.candidates);
            } else {
                h.rejectionCode = out.error().code;
                h.rejection = out.error().message;
            }
            h.slot = slot;
            h.attempt = attempt;
            h.engine = kSlotEngines[slot];
            h.seed = seed;
            if (h.valid) {
                h.index = static_cast<int>(set.candidates.size());
                set.candidates.push_back(std::move(h));
                break;
            }
            h.index = -1;
            set.rejectedCandidates.push_back(std::move(h));
        }
    }
    set.produced = static_cast<int>(set.candidates.size());
    set.rejected = static_cast<int>(set.rejectedCandidates.size());
    return set;
}

Status keepHook(HookSet& set, int index) {
    if (index < -1 || index >= static_cast<int>(set.candidates.size()))
        return Status::fail("hooks.keep", "keep index " + std::to_string(index) + " is not -1 (none) or a candidate index 0.." +
                                              std::to_string(static_cast<int>(set.candidates.size()) - 1));
    set.kept = index;
    return okStatus();
}

Json toJson(const HookSet& set) {
    JsonArray cand, rej;
    for (const auto& c : set.candidates) cand.push_back(candidateJson(c));
    for (const auto& c : set.rejectedCandidates) rej.push_back(candidateJson(c));
    Json o = Json::object();
    o["schema"] = Json(kHooksSchema);
    o["requested"] = Json(set.requested);
    o["produced"] = Json(set.produced);
    o["rejected"] = Json(set.rejected);
    o["range"] = Json(JsonObject{{"low", Json(set.low)},
                                 {"high", Json(set.high)},
                                 {"declared", Json(true)},
                                 {"note", Json("declared range; not a singability guarantee")}});
    o["candidates"] = Json(std::move(cand));
    o["rejected_candidates"] = Json(std::move(rej));
    o["kept"] = set.kept && *set.kept >= 0 ? Json(*set.kept) : Json();
    o["kept_none"] = Json(set.kept.has_value() && *set.kept == -1);
    return o;
}

}  // namespace mg::analysis
