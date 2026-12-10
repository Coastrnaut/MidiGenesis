// Fault locator and failure taxonomy (MG-763, R6-094). See include/midigenesis/orchestration/autonomy_faults.h and
// specs/763-mg-763-fault-locator-and-failure-taxonomy/contracts/failure-taxonomy.md. Core module: no Qt, no network.
#include "midigenesis/orchestration/autonomy_faults.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>

#include "midigenesis/core/project.h"

namespace mg::orch {

namespace {

const char* kMusic = "music";
const char* kAlbum = "album";
const char* kProcess = "process";

}  // namespace

const std::vector<FailureCode>& failureCodes() {
    static const std::vector<FailureCode> table = {
        {"auto.music.tempo", kMusic, "realised tempo differs from the brief, or a steady tempo drift inside a section", "section", "tempo"},
        {"auto.music.metre", kMusic, "realised metre differs from the brief", "song", "plan"},
        {"auto.music.key", kMusic, "realised key differs from the brief", "song", "plan"},
        {"auto.music.length", kMusic, "realised length differs from the brief", "song", "plan"},
        {"auto.music.sections", kMusic, "section count or bars per section differ from the brief (located to the missing bars)", "section", "section"},
        {"auto.music.chord_fit", kMusic, "chord-tone share below the threshold (located to the bars with no chord tone)", "track_bars", "track_bars"},
        {"auto.music.register_collision", kMusic, "notes of a non-bass track at or below the bass's highest note in a 2-bar window", "track_bars", "track_bars"},
        {"auto.music.recurrence", kMusic, "exact recurrence over the declared ceiling (located to the copied bars)", "track_bars", "track_bars"},
        {"auto.music.seam", kMusic, "a section seam outside its band (held-out guard: reported, never repaired)", "section", "none"},
        {"auto.music.located", kMusic, "a located constraint of the brief is not met", "track_bars", "track_bars"},
        {"auto.album.palette", kAlbum, "a track uses a program outside the album palette or misses the harmonic signature", "album_track", "track"},
        {"auto.album.duplicate", kAlbum, "a pair of tracks is a near duplicate (located to the later track)", "album_track", "track"},
        {"auto.album.motif_coverage", kAlbum, "a bible motif is not above chance on the album (located to each track without it)", "album_track", "track"},
        {"auto.album.relation", kAlbum, "a declared song-to-song key, tempo or seam relation fails (located to the seam)", "album_seam", "track"},
        {"auto.process.provider_refusal", kProcess, "the provider refused the request", "run", "none"},
        {"auto.process.malformed_reply", kProcess, "the reply is not a valid MGL plan", "run", "none"},
        {"auto.process.lint_failure", kProcess, "the reply parses but fails an MGL lint rule of error severity", "run", "none"},
        {"auto.process.timeout", kProcess, "the provider request timed out", "run", "none"},
        {"auto.process.budget_stop", kProcess, "a budget stop rule ended the run", "run", "none"},
        {"auto.process.lock_refusal", kProcess, "the repair target is locked or excluded by the person", "run", "none"},
        {"auto.process.stale_revision", kProcess, "the song changed under the step (stale revision)", "run", "none"},
        {"auto.process.no_candidate", kProcess, "no repair candidate was returned", "run", "none"},
        {"auto.process.recheck_refusal", kProcess, "the full re-check refused a candidate that breaks a satisfied check", "run", "none"},
        {kUnclassifiedCode, kUnclassifiedCode, "a failure the taxonomy does not know (raw code kept, counted)", "run", "none"},
    };
    return table;
}

const FailureCode* failureCode(std::string_view code) {
    for (const auto& c : failureCodes())
        if (c.code == code) return &c;
    return nullptr;
}

Json taxonomyJson() {
    Json codes = Json::array();
    for (const auto& c : failureCodes())
        codes.push(Json(JsonObject{{"code", Json(c.code)}, {"family", Json(c.family)}, {"meaning", Json(c.meaning)},
                                   {"location_kind", Json(c.locationKind)}, {"repair_target", Json(c.repairTarget)}}));
    return Json(JsonObject{{"version", Json(kTaxonomyVersion)}, {"codes", std::move(codes)}});
}

std::string taxonomyHash() { return sha256Hex(taxonomyJson().dump()); }

Json FaultLocation::toJson() const {
    JsonObject o{{"kind", Json(kind)}};
    if (!track.empty()) o["track"] = Json(track);
    if (!section.empty()) o["section"] = Json(section);
    if (fromBar > 0) {
        o["from_bar"] = Json(fromBar);
        o["to_bar"] = Json(toBar);
    }
    if (!seamA.empty()) o["seam"] = Json(JsonArray{Json(seamA), Json(seamB)});
    return Json(std::move(o));
}

Json TaxonomyFault::toJson() const {
    JsonObject o{{"code", Json(code)}, {"where", where.toJson()}, {"repair_target", Json(repairTarget)}, {"source", Json(source)}};
    if (!rawCode.empty()) o["raw_code"] = Json(rawCode);
    return Json(std::move(o));
}

void sortFaults(std::vector<TaxonomyFault>& faults) {
    std::stable_sort(faults.begin(), faults.end(), [](const TaxonomyFault& a, const TaxonomyFault& b) {
        const int fa = a.where.fromBar > 0 ? a.where.fromBar : 0, fb = b.where.fromBar > 0 ? b.where.fromBar : 0;
        return std::make_tuple(!a.hard, fa, a.where.track, a.code) < std::make_tuple(!b.hard, fb, b.where.track, b.code);
    });
}

namespace {

TaxonomyFault makeFault(const std::string& code, FaultLocation where, std::string source, std::string raw = {}) {
    TaxonomyFault f;
    f.code = code;
    const FailureCode* fc = failureCode(code);
    if (where.kind.empty()) where.kind = fc ? fc->locationKind : "run";
    f.where = std::move(where);
    f.repairTarget = fc ? fc->repairTarget : "none";
    f.source = std::move(source);
    f.rawCode = std::move(raw);
    f.hard = code != "auto.music.recurrence" && code != "auto.music.seam";
    return f;
}

// ---------------- song scan (bar level) ----------------

int pc(int p) { return ((p % 12) + 12) % 12; }

bool pitched(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

double meanPitch(const Track& t) {
    std::int64_t sum = 0;
    for (const auto& n : t.notes) sum += n.pitch;
    return t.notes.empty() ? 0.0 : static_cast<double>(sum) / static_cast<double>(t.notes.size());
}

// Bass track (the R6-036 definition): the first pitched Bass-role track, else with two or more pitched tracks the one
// with the lowest mean pitch.
int bassTrack(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && c.tracks[i].role == TrackRole::Bass) return static_cast<int>(i);
    int best = -1, count = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (!pitched(c.tracks[i])) continue;
        ++count;
        if (best < 0 || meanPitch(c.tracks[i]) < meanPitch(c.tracks[static_cast<std::size_t>(best)])) best = static_cast<int>(i);
    }
    return count >= 2 ? best : -1;
}

// Top voice (R6-018): the first pitched Lead track, else the pitched track with the highest mean pitch.
int topVoice(const Composition& c) {
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && c.tracks[i].role == TrackRole::Lead) return static_cast<int>(i);
    int best = -1;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (pitched(c.tracks[i]) && (best < 0 || meanPitch(c.tracks[i]) > meanPitch(c.tracks[static_cast<std::size_t>(best)]))) best = static_cast<int>(i);
    return best;
}

int songBars(const Composition& c) {
    int bars = 0;
    for (const auto& s : c.sections) bars = std::max(bars, s.startBar + s.bars);
    Tick end = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) end = std::max(end, n.end());
    if (end > 0) bars = std::max(bars, c.timeMap.tickToBar(end - 1).bar + 1);
    return bars;
}

const ChordEvent* chordAt(const Composition& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return &ch;
    return nullptr;
}

bool inChord(const ChordEvent* ch, int pitch) {
    return ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(pitch)) != ch->pitchClasses.end();
}

std::string sectionAt(const Composition& c, int bar0) {
    for (const auto& s : c.sections)
        if (bar0 >= s.startBar && bar0 < s.startBar + s.bars) return s.label;
    return {};
}

FaultLocation bars(const Composition& c, const std::string& track, int bar0, int last0) {
    FaultLocation w;
    w.kind = track.empty() ? "section" : "track_bars";
    w.track = track;
    w.section = sectionAt(c, bar0);
    w.fromBar = bar0 + 1;
    w.toBar = last0 + 1;
    return w;
}

// chord fit: a bar of a pitched non-bass track whose starting notes (with a chord sounding) hold no chord tone, when
// that is unlikely under the track's own chord-tone rate p over its other bars: (1 - p)^n < kChordSurprise for the
// bar's n notes (a bar of passing tones on a track that often plays them is not a fault).
constexpr double kChordSurprise = 0.2;
std::vector<TaxonomyFault> scanChordFit(const Composition& c) {
    std::vector<TaxonomyFault> out;
    if (c.chords.empty()) return out;
    const int nb = songBars(c), bass = bassTrack(c);
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& t = c.tracks[i];
        if (!pitched(t) || static_cast<int>(i) == bass || t.role == TrackRole::Bass) continue;
        std::vector<int> total(static_cast<std::size_t>(nb), 0), tones(static_cast<std::size_t>(nb), 0);
        for (const auto& n : t.notes) {
            const ChordEvent* ch = chordAt(c, n.start);
            if (!ch) continue;
            const int b = c.timeMap.tickToBar(n.start).bar;
            if (b < 0 || b >= nb) continue;
            ++total[static_cast<std::size_t>(b)];
            if (inChord(ch, n.pitch)) ++tones[static_cast<std::size_t>(b)];
        }
        int allTotal = 0, allTones = 0;
        for (int b = 0; b < nb; ++b) {
            allTotal += total[static_cast<std::size_t>(b)];
            allTones += tones[static_cast<std::size_t>(b)];
        }
        for (int b = 0; b < nb; ++b) {
            const int n = total[static_cast<std::size_t>(b)];
            if (n < 1 || tones[static_cast<std::size_t>(b)] != 0) continue;
            const int restTotal = allTotal - n;
            if (restTotal <= 0) continue;
            const double p = static_cast<double>(allTones) / static_cast<double>(restTotal);
            if (std::pow(1.0 - p, n) >= kChordSurprise) continue;
            out.push_back(makeFault("auto.music.chord_fit", bars(c, t.name, b, b), "scan"));
        }
    }
    return out;
}

// register collision: in a 2-bar window, at least two notes of one non-bass pitched track start at or below the
// highest bass note sounding in the window and below the lowest note the track plays outside the window (notes pushed
// out of the track's own register). Flagged windows of one track that touch form one fault, located to the window
// holding the most such notes (ties: the earliest whose first bar holds one of them).
std::vector<TaxonomyFault> scanRegister(const Composition& c) {
    std::vector<TaxonomyFault> out;
    const int bi = bassTrack(c);
    if (bi < 0) return out;
    const Track& bass = c.tracks[static_cast<std::size_t>(bi)];
    const int nb = songBars(c);
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& t = c.tracks[i];
        if (static_cast<int>(i) == bi || !pitched(t) || t.role == TrackRole::Bass) continue;
        struct Win { int bar, count, first; };
        std::vector<Win> flagged;
        for (int b = 0; b + 2 <= nb; ++b) {
            const Tick a = c.timeMap.barToTick(b), m = c.timeMap.barToTick(b + 1), e = c.timeMap.barToTick(b + 2);
            int high = -1;
            for (const auto& n : bass.notes)
                if (n.start < e && n.end() > a) high = std::max(high, n.pitch);
            if (high < 0) continue;
            int outsideLow = 128;
            for (const auto& n : t.notes)
                if (n.start < a || n.start >= e) outsideLow = std::min(outsideLow, n.pitch);
            int count = 0, first = 0;
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < e && n.pitch <= high && n.pitch < outsideLow) {
                    ++count;
                    if (n.start < m) ++first;
                }
            if (count >= 2) flagged.push_back(Win{b, count, first});
        }
        for (std::size_t k = 0; k < flagged.size();) {
            std::size_t end = k + 1;
            while (end < flagged.size() && flagged[end].bar <= flagged[end - 1].bar + 2) ++end;
            const Win* best = nullptr;
            for (std::size_t q = k; q < end; ++q) {
                const Win& w = flagged[q];
                if (!best || w.count > best->count || (w.count == best->count && best->first == 0 && w.first > 0)) best = &w;
            }
            out.push_back(makeFault("auto.music.register_collision", bars(c, t.name, best->bar, best->bar + 1), "scan"));
            k = end;
        }
    }
    return out;
}

// sections: with the brief's sections, every section shorter than its target, located to its missing bars (the bars
// after its realised end); without them, a bar between two sections that no section covers.
std::vector<TaxonomyFault> scanSections(const Composition& c, const LoopCriteria* criteria) {
    std::vector<TaxonomyFault> out;
    if (criteria && criteria->brief.sections) {
        const auto& want = *criteria->brief.sections;
        for (std::size_t i = 0; i < c.sections.size() && i < want.size(); ++i) {
            const Section& s = c.sections[i];
            if (s.bars >= want[i].bars) continue;
            FaultLocation w;
            w.kind = "section";
            w.section = s.label;
            w.fromBar = s.startBar + s.bars + 1;
            w.toBar = s.startBar + want[i].bars;
            out.push_back(makeFault("auto.music.sections", w, "scan"));
        }
        return out;
    }
    for (std::size_t i = 0; i + 1 < c.sections.size(); ++i) {
        const Section& s = c.sections[i];
        const int end = s.startBar + s.bars, next = c.sections[i + 1].startBar;
        if (next <= end) continue;
        FaultLocation w;
        w.kind = "section";
        w.section = s.label;
        w.fromBar = end + 1;
        w.toBar = next;
        out.push_back(makeFault("auto.music.sections", w, "scan"));
    }
    return out;
}

// tempo: a section of at least 2 bars with tempo changes inside it that move steadily one way (at least two, each at a
// bar start, all faster or all slower than the one before).
std::vector<TaxonomyFault> scanTempo(const Composition& c) {
    std::vector<TaxonomyFault> out;
    for (const auto& s : c.sections) {
        if (s.bars < 2) continue;
        const Tick a = c.timeMap.barToTick(s.startBar), e = c.timeMap.barToTick(s.startBar + s.bars);
        std::vector<std::uint32_t> micros;
        for (int k = 0; k < s.bars; ++k) micros.push_back(c.timeMap.microsAt(c.timeMap.barToTick(s.startBar + k)));
        int inside = 0;
        for (const auto& tc : c.timeMap.tempos())
            if (tc.tick > a && tc.tick < e) ++inside;
        if (inside < 2) continue;
        bool up = true, down = true;
        for (std::size_t k = 1; k < micros.size(); ++k) {
            if (!(micros[k] > micros[k - 1])) up = false;
            if (!(micros[k] < micros[k - 1])) down = false;
        }
        if (!up && !down) continue;
        out.push_back(makeFault("auto.music.tempo", bars(c, {}, s.startBar, s.startBar + s.bars - 1), "scan"));
    }
    return out;
}

using NoteKey = std::tuple<Tick, Tick, int, int>;
std::vector<NoteKey> barKeys(const Track& t, Tick a, Tick e) {
    std::vector<NoteKey> k;
    for (const auto& n : t.notes)
        if (n.start >= a && n.start < e) k.emplace_back(n.start - a, n.duration, n.pitch, n.velocity);
    std::sort(k.begin(), k.end());
    return k;
}

// recurrence (only when the guard is over its ceiling): on the top voice, the longest run (at least 3) of bars that
// exactly copy the bar before the run (a source bar with at least 4 notes); located to the copies, earliest first.
std::vector<TaxonomyFault> scanRecurrence(const Composition& c) {
    std::vector<TaxonomyFault> out;
    const int top = topVoice(c);
    if (top < 0) return out;
    const Track& t = c.tracks[static_cast<std::size_t>(top)];
    const int nb = songBars(c);
    int bestFrom = -1, bestLen = 0;
    for (int b = 0; b < nb; ++b) {
        const Tick a = c.timeMap.barToTick(b), bpt = c.timeMap.ticksPerBar(b);
        const auto src = barKeys(t, a, a + bpt);
        if (src.size() < 4) continue;
        int k = 1;
        while (b + k < nb && c.timeMap.ticksPerBar(b + k) == bpt && barKeys(t, a + k * bpt, a + (k + 1) * bpt) == src) ++k;
        const int copies = k - 1;
        if (copies >= 3 && copies > bestLen) {
            bestLen = copies;
            bestFrom = b + 1;
        }
    }
    if (bestFrom >= 0) out.push_back(makeFault("auto.music.recurrence", bars(c, t.name, bestFrom, bestFrom + bestLen - 1), "scan"));
    return out;
}

std::string codeOfCheck(const LoopCheck& ch) {
    if (ch.family == "brief") {
        const std::string f = ch.id.substr(ch.id.find('.') + 1);
        if (f == "tempo" || f == "metre" || f == "key" || f == "length" || f == "sections") return "auto.music." + f;
        return kUnclassifiedCode;
    }
    if (ch.family == "chord_fit") return "auto.music.chord_fit";
    if (ch.family == "located") return "auto.music.located";
    return kUnclassifiedCode;
}

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }

}  // namespace

std::vector<TaxonomyFault> TaxonomyLocator::locateAll(const LoopEvaluation& e, const Composition& song, const LoopCriteria* criteria) const {
    std::vector<TaxonomyFault> out;
    std::vector<TaxonomyFault> scanned;
    auto add = [&](std::vector<TaxonomyFault> f) { scanned.insert(scanned.end(), f.begin(), f.end()); };
    add(scanChordFit(song));
    add(scanRegister(song));
    add(scanSections(song, criteria));
    add(scanTempo(song));
    if (e.guardFlagged) add(scanRecurrence(song));
    std::set<std::string> scannedCodes;
    for (const auto& f : scanned) scannedCodes.insert(f.code);
    // Failed checks: each is one fault unless the scan located its code (then the scan's faults carry the location).
    for (const auto& ch : e.checks) {
        if (ch.satisfied) continue;
        const std::string code = codeOfCheck(ch);
        if (scannedCodes.count(code)) {
            for (auto& f : scanned)
                if (f.code == code && f.source == "scan") f.source = ch.id;
            continue;
        }
        FaultLocation w;
        if (ch.family == "brief") w.kind = code == "auto.music.tempo" || code == "auto.music.sections" ? "section" : "song";
        else {
            w.kind = "track_bars";
            w.track = ch.track;
            w.fromBar = ch.fromBar;
            w.toBar = ch.toBar;
            w.section = sectionAt(song, ch.fromBar - 1);
        }
        out.push_back(makeFault(code, w, ch.id, code == kUnclassifiedCode ? ch.id : std::string()));
    }
    if (e.guardFlagged && !scannedCodes.count("auto.music.recurrence")) {
        FaultLocation w;
        w.kind = "song";
        out.push_back(makeFault("auto.music.recurrence", w, "guard", kLoopRecurrenceCode));
    }
    out.insert(out.end(), scanned.begin(), scanned.end());
    sortFaults(out);
    return out;
}

std::optional<LocatedFault> TaxonomyLocator::locate(const LoopEvaluation& e) {
    // Without a song only the checks are known: the first failed repairable check in FR-004 order (its window).
    std::vector<const LoopCheck*> failed;
    for (const auto& c : e.checks)
        if (!c.satisfied && c.repairable) failed.push_back(&c);
    if (failed.empty()) return std::nullopt;
    std::stable_sort(failed.begin(), failed.end(), [](const LoopCheck* a, const LoopCheck* b) {
        return std::make_tuple(a->fromBar, a->track, codeOfCheck(*a), a->id) < std::make_tuple(b->fromBar, b->track, codeOfCheck(*b), b->id);
    });
    const LoopCheck& c = *failed.front();
    LocatedFault f{c.id, c.track, c.fromBar, c.toBar, "engine"};
    f.code = codeOfCheck(c);
    FaultLocation w;
    w.kind = "track_bars";
    w.track = c.track;
    w.fromBar = c.fromBar;
    w.toBar = c.toBar;
    if (song_) w.section = sectionAt(*song_, c.fromBar - 1);
    f.where = w.toJson();
    return f;
}

std::optional<LocatedFault> TaxonomyLocator::locateIn(const LoopEvaluation& e, const mgl::Project& project, const LoopCriteria* criteria) {
    const auto all = locateAll(e, project.score, criteria);
    // The repair goes to the first fault that comes from a failed repairable check; it keeps that check's window
    // (MG-758 repair contract). The rest stay in the record.
    for (const auto& f : all) {
        const LoopCheck* c = e.check(f.source);
        if (!c || c->satisfied || !c->repairable) continue;
        LocatedFault out{c->id, c->track, c->fromBar, c->toBar, "engine"};
        out.code = f.code;
        out.where = f.where.toJson();
        out.located = static_cast<int>(all.size());
        return out;
    }
    return std::nullopt;
}

std::optional<TaxonomyFault> classifyStep(const LoopStep& s) {
    FaultLocation run;
    run.kind = "run";
    const std::string src = "step:" + std::to_string(s.index);
    if (s.kind == "stop") {
        if (startsWith(s.reason, "budget_")) return makeFault("auto.process.budget_stop", run, src, s.reason);
        return std::nullopt;  // the stop of a failure is counted at its failing step
    }
    const std::string& code = s.code;
    if (code.empty()) return std::nullopt;
    if (s.kind == "check" && code == kLoopRecurrenceCode) return std::nullopt;  // recorded on the starting song
    if (s.kind == "select" && code == "not_better") return std::nullopt;       // a decision, not a failure
    auto tail = [&](std::string_view p) { return code.substr(p.size()); };
    if (startsWith(code, "plan_refused:") || startsWith(code, "no_candidate:")) {
        const std::string raw = startsWith(code, "plan_refused:") ? tail("plan_refused:") : tail("no_candidate:");
        if (raw == "timeout") return makeFault("auto.process.timeout", run, src, code);
        if (startsWith(code, "no_candidate:")) return makeFault("auto.process.no_candidate", run, src, code);
        if (raw == "refusal" || raw == "policy_refused") return makeFault("auto.process.provider_refusal", run, src, code);
        return makeFault(kUnclassifiedCode, run, src, code);
    }
    if (startsWith(code, "plan_malformed:")) {
        const std::string raw = tail("plan_malformed:");
        if (startsWith(raw, "lint.")) return makeFault("auto.process.lint_failure", run, src, code);
        if (startsWith(raw, "mgl.")) return makeFault("auto.process.malformed_reply", run, src, code);
        return makeFault(kUnclassifiedCode, run, src, code);
    }
    if (code == "lock" || code == "excluded" || code == "span_leak") return makeFault("auto.process.lock_refusal", run, src, code);
    if (startsWith(code, "repair_refused:")) {
        if (code.find("stale") != std::string::npos) return makeFault("auto.process.stale_revision", run, src, code);
        return makeFault(kUnclassifiedCode, run, src, code);
    }
    if (code == kRecheckBrokenCode) return makeFault("auto.process.recheck_refusal", run, src, code);
    if (code == kLoopRecurrenceCode) {
        FaultLocation w;
        w.kind = "song";
        return makeFault("auto.music.recurrence", w, src, code);
    }
    if (startsWith(code, "not_admitted:")) {
        if (code.find("limit") != std::string::npos) return makeFault("auto.process.budget_stop", run, src, code);
        return makeFault(kUnclassifiedCode, run, src, code);
    }
    return makeFault(kUnclassifiedCode, run, src, code);
}

TaxonomyFault classifyError(const Error& error) {
    FaultLocation run;
    run.kind = "run";
    if (error.code.find("stale") != std::string::npos) return makeFault("auto.process.stale_revision", run, "error", error.code);
    if (error.code.find("lock") != std::string::npos) return makeFault("auto.process.lock_refusal", run, "error", error.code);
    return makeFault(kUnclassifiedCode, run, "error", error.code);
}

std::vector<TaxonomyFault> classifyAlbum(const Json& j) {
    std::vector<TaxonomyFault> out;
    auto track = [](const std::string& t) {
        FaultLocation w;
        w.kind = "album_track";
        w.track = t;
        return w;
    };
    auto seam = [](const Json& tracks) {
        FaultLocation w;
        w.kind = "album_seam";
        if (tracks.isArray() && tracks.asArray().size() == 2) {
            w.seamA = tracks.asArray()[0].asString();
            w.seamB = tracks.asArray()[1].asString();
        }
        return w;
    };
    const Json& cons = j["constraints"];
    for (const char* part : {"palette", "signature"})
        if (cons[std::string_view(part)]["tracks"].isArray())
            for (const auto& t : cons[std::string_view(part)]["tracks"].asArray())
                if (t["outcome"].asString() == "fail")
                    out.push_back(makeFault("auto.album.palette", track(t["track"].asString()), std::string("album:") + part, std::string("album.") + part));
    if (j["duplicates"]["pairs"].isArray())
        for (const auto& p : j["duplicates"]["pairs"].asArray())
            if (p["verdict"].asString() == "flagged")
                out.push_back(makeFault("auto.album.duplicate", track(p["b"].asString()), "album:duplicates", "album.duplicate:" + p["a"].asString()));
    if (j["motif_map"]["motifs"].isArray())
        for (const auto& m : j["motif_map"]["motifs"].asArray()) {
            if (m["status"].asString() != "searched" || m["coverage"]["verdict"].asString() != "within_chance") continue;
            for (const auto& c : m["cells"].asArray())
                if (c["status"].asString() == "searched" && !c["found"].asBool(false))
                    out.push_back(makeFault("auto.album.motif_coverage", track(c["song"].asString()), "album:motif_map", "album.motif:" + m["name"].asString()));
        }
    const Json& rel = j["relations"];
    if (rel["pairs"].isArray())
        for (const auto& p : rel["pairs"].asArray())
            for (const char* f : {"key", "tempo"})
                if (p[std::string_view(f)]["outcome"].asString() == "fail")
                    out.push_back(makeFault("auto.album.relation", seam(p["tracks"]), "album:relations", std::string("album.relation.") + f));
    if (rel["seams"].isArray())
        for (const auto& s : rel["seams"].asArray())
            if (s["metrics"].isObject())
                for (const auto& [id, m] : s["metrics"].asObject())
                    if (m["outcome"].asString() == "fail") out.push_back(makeFault("auto.album.relation", seam(s["tracks"]), "album:relations", "album.seam." + id));
    // Album order: the faults come in check order; within a check the album order of the report is kept.
    return out;
}

std::map<std::string, int> countFaults(const LoopRun& run, const std::vector<TaxonomyFault>& located, const Error* runError) {
    std::map<std::string, int> counts;
    for (const auto& f : located) ++counts[f.code];
    for (const auto& s : run.steps)
        if (auto f = classifyStep(s)) ++counts[f->code];
    if (runError) ++counts[classifyError(*runError).code];
    return counts;
}

Json faultCountsJson(const std::map<std::string, int>& counts) {
    JsonObject c;
    int total = 0;
    for (const auto& [k, v] : counts) {
        c[k] = Json(v);
        total += v;
    }
    return Json(JsonObject{{"version", Json(kTaxonomyVersion)}, {"counts", Json(std::move(c))}, {"total", Json(total)}});
}

}  // namespace mg::orch
