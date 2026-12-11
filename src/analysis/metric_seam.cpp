// MG-756 (R6-014) seam metrics: six descriptors per section boundary on the realised notes. Frozen definitions:
// docs/lab/engineering/rounds/round6/contracts/seam-metrics.md (this file implements that text; a change there needs a
// deviation entry in seam-metrics.frozen.json). The cadence entry comes only from the MG-753 realised-notes cadence
// checker in the MG-736 notes_only key. Qt-free, no I/O, deterministic.
#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/core/call_guard.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <utility>

#include "metric_families.h"
#include "midigenesis/core/project.h"
#include "midigenesis/theory/checkers_harmony.h"

namespace mg::analysis {

namespace {

const char* const kPitchJump = "seam.pitch_jump";
const char* const kDensity = "seam.density_step";
const char* const kContinuity = "seam.harmonic_continuity";
const char* const kCadence = "seam.cadence_at_boundary";
const char* const kLongNote = "seam.closing_long_note";
const char* const kTonic = "seam.closing_tonic";

const char* const kConsumerRule =
    "boundaries whose cadence scope is diagnostic_polyphonic or diagnostic_unquantised are excluded from primaries or "
    "reported separately with their counts, never pooled (MG-753 FR-023)";

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.6g", v);
    return buf;
}

struct SectionSpan {
    Tick start = 0, end = 0;
    std::size_t order = 0;
    std::string label;
};

std::vector<SectionSpan> sectionSpans(const Composition& c) {
    std::vector<SectionSpan> out;
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        const auto& s = c.sections[i];
        out.push_back({c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + s.bars), i, s.label});
    }
    std::stable_sort(out.begin(), out.end(), [](const SectionSpan& a, const SectionSpan& b) { return a.start < b.start; });
    return out;
}

std::set<int> pcsSounding(const Composition& c, Tick a, Tick b) {
    std::set<int> pcs;
    for (const auto& t : c.tracks) {
        if (!detail::isPitched(t)) continue;
        for (const auto& n : t.notes)
            if (n.duration > 0 && n.start < b && n.end() > a) pcs.insert(((n.pitch % 12) + 12) % 12);
    }
    return pcs;
}

double onsetsPerQuarter(const Composition& c, int bar) {
    const Tick a = c.timeMap.barToTick(bar);
    const Tick len = c.timeMap.ticksPerBar(bar);
    std::size_t n = 0;
    for (const auto& t : c.tracks)
        for (const auto& note : t.notes)
            if (note.duration > 0 && note.start >= a && note.start < a + len) ++n;
    const double quarters = double(len) / double(c.timeMap.ppq());
    return quarters > 0 ? double(n) / quarters : 0.0;
}

// The scored notes (red-team M4): per track, the pitch sequence and the exact note list in onset order.
void scoreNotes(const Composition& c, SeamReport& r) {
    std::string ids, all;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        std::vector<Note> notes = c.tracks[i].notes;
        std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        std::string pitches, lines;
        for (const auto& n : notes) {
            pitches += std::to_string(n.pitch) + ",";
            lines += std::to_string(n.start) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ":" +
                     std::to_string(n.velocity) + "\n";
        }
        SeamScoredTrack t;
        t.index = int(i);
        t.name = c.tracks[i].name;
        t.notes = int(notes.size());
        t.identitySha256 = sha256Hex(pitches);
        t.notesSha256 = sha256Hex(lines);
        ids += t.identitySha256 + "\n";
        all += t.notesSha256 + "\n";
        r.scoredTracks.push_back(std::move(t));
    }
    r.scoredIdentitySha256 = sha256Hex(ids);
    r.scoredNotesSha256 = sha256Hex(all);
}

// The cadence entry per boundary from the realised report (contract: phrase end of the section that ends at B).
std::pair<std::string, std::string> cadenceAt(const theory::CadenceModeReport& r, Tick B) {
    for (const auto& na : r.notApplicable)
        if (!na.tick) return {"", na.reason};  // rule level: applies to every boundary
    for (const auto& na : r.notApplicable)
        if (na.tick && *na.tick == B && na.reason == "unknown_phrase_end") return {"", na.reason};
    std::optional<Tick> tf;
    if (r.spans.isArray())
        for (const auto& s : r.spans.asArray()) {
            const Tick a = s.asArray().at(0).asInt(), b = s.asArray().at(1).asInt();
            if (a <= B - 1 && B - 1 < b) tf = a;
        }
    if (!tf) return {"", "unknown_phrase_end"};
    for (const auto& f : r.findings)
        if (f.tick == *tf) return {f.subtype, ""};
    for (const auto& na : r.notApplicable)
        if (na.tick && *na.tick == *tf) return {"", na.reason};
    return {"", "unknown_phrase_end"};
}

}  // namespace

bool seamCadenceCounts(const std::string& subtype) { return subtype == "PAC" || subtype == "IAC" || subtype == "HC"; }

const std::vector<std::string>& seamMetricIds() {
    static const std::vector<std::string> ids = {kPitchJump, kDensity, kContinuity, kCadence, kLongNote, kTonic};
    return ids;
}

SeamReport seamReport(const Composition& c) {
    SeamReport r;
    const Tick Q = c.timeMap.ppq();
    const auto sections = sectionSpans(c);
    std::vector<Tick> ticks;
    for (const auto& s : sections)
        if (s.start > 0) ticks.push_back(s.start);
    std::sort(ticks.begin(), ticks.end());
    ticks.erase(std::unique(ticks.begin(), ticks.end()), ticks.end());

    scoreNotes(c, r);
    theory::CadenceModeReport realised;
    bool cadenceOk = false;
    std::string cadenceError = "no_key";
    if (!ticks.empty()) {
        theory::CadenceOptions co;
        co.quantisationGuard = theory::QuantisationGuard::V2;  // MG-885 (seam deviation 2): E17 onset-only scope rule
        co.voiceSeparation = theory::VoiceSeparation::Sep1;    // MG-890 (seam deviation 3): V7 outer-voice separation
        auto cr = theory::checkCadences(c, co);
        if (!cr.ok()) {
            cadenceError = "cadence_checker_error";  // red-team m2: an error is not a missing key
        } else {
            realised = cr->realised;
            cadenceOk = true;
            r.key = realised.key;
            r.cadenceScope = realised.scope;
            r.cadenceScopeFlags = realised.scopeFlags;
        }
    }
    const auto melody = detail::melodyLineOf(c);

    int index = 0;
    for (Tick B : ticks) {
        SeamBoundary b;
        b.index = index++;
        b.tick = B;
        b.bar = c.timeMap.tickToBar(B).bar + 1;
        const SectionSpan* before = nullptr;
        const SectionSpan* after = nullptr;
        for (const auto& s : sections) {
            if (s.start < B && (!before || s.start > before->start)) before = &s;  // stable order keeps the first declared
            if (s.start == B && (!after || s.order < after->order)) after = &s;
        }
        if (before) b.sectionBefore = before->label;
        if (after) b.sectionAfter = after->label;
        const Tick beforeStart = before ? before->start : 0;
        const Tick afterEnd = after ? after->end : B;

        const Note* last = nullptr;
        const Note* first = nullptr;
        for (const auto& n : melody) {
            if (n.start >= beforeStart && n.start < B && (!last || n.start >= last->start)) last = &n;
            if (n.start >= B && n.start < afterEnd && (!first || n.start < first->start)) first = &n;
        }
        // pitch jump
        if (!last) b.unknown[kPitchJump] = "no_melody_before";
        else if (!first) b.unknown[kPitchJump] = "no_melody_after";
        else b.values[kPitchJump] = std::abs(first->pitch - last->pitch);
        // density step
        {
            const double db = onsetsPerQuarter(c, c.timeMap.tickToBar(B - 1).bar);
            const double da = onsetsPerQuarter(c, c.timeMap.tickToBar(B).bar);
            const double m = std::max(da, db);
            if (m <= 0) b.unknown[kDensity] = "silent_both";
            else b.values[kDensity] = std::abs(da - db) / m;
        }
        // harmonic continuity
        {
            const auto pb = pcsSounding(c, B - Q, B);
            const auto pa = pcsSounding(c, B, B + Q);
            if (pb.empty()) b.unknown[kContinuity] = "no_harmony_before";
            else if (pa.empty()) b.unknown[kContinuity] = "no_harmony_after";
            else {
                std::size_t inter = 0;
                for (int p : pb) inter += pa.count(p);
                b.values[kContinuity] = double(inter) / double(pb.size() + pa.size() - inter);
            }
        }
        // cadence at boundary
        if (!cadenceOk) {
            b.unknown[kCadence] = cadenceError;
        } else {
            const auto [subtype, reason] = cadenceAt(realised, B);
            if (!reason.empty()) b.unknown[kCadence] = reason;
            else {
                b.cadenceSubtype = subtype;
                b.values[kCadence] = seamCadenceCounts(subtype) ? 1.0 : 0.0;  // red-team B3: PC, DC, none count 0
            }
        }
        // closing long note and closing tonic
        if (!last) {
            b.unknown[kLongNote] = "no_melody_before";
            b.unknown[kTonic] = "no_melody_before";
        } else {
            b.values[kLongNote] = 4 * last->duration >= 5 * Q ? 1.0 : 0.0;
            if (!r.key) b.unknown[kTonic] = "no_key";
            else b.values[kTonic] = ((last->pitch % 12) + 12) % 12 == ((r.key->tonic % 12) + 12) % 12 ? 1.0 : 0.0;
        }
        r.boundaries.push_back(std::move(b));
    }

    for (const auto& id : seamMetricIds()) {
        SeamSongValue v;
        double sum = 0;
        for (const auto& b : r.boundaries) {
            auto it = b.values.find(id);
            if (it == b.values.end()) continue;
            sum += it->second;
            ++v.defined;
        }
        if (r.boundaries.empty()) v.reason = "no_boundary";
        else if (v.defined == 0) v.reason = "no_defined_boundary";
        else {
            v.unknown = false;
            v.raw = sum / v.defined;
            v.value = id == kPitchJump ? std::min(1.0, v.raw / 12.0) : v.raw;
        }
        r.song[id] = v;
    }
    return r;
}

Json seamReportToJson(const SeamReport& r) {
    Json j = Json::object();
    j["schema"] = kSeamReportSchema;
    Json bs = Json::array();
    for (const auto& b : r.boundaries) {
        Json e = Json::object();
        e["index"] = b.index;
        e["tick"] = Json(static_cast<std::int64_t>(b.tick));
        e["bar"] = b.bar;
        e["section_before"] = b.sectionBefore;
        e["section_after"] = b.sectionAfter;
        Json vals = Json::object();
        Json unk = Json::object();
        for (const auto& id : seamMetricIds()) {
            auto it = b.values.find(id);
            vals[id] = it == b.values.end() ? Json() : Json(it->second);
            auto u = b.unknown.find(id);
            if (u != b.unknown.end()) unk[id] = u->second;
        }
        e["values"] = vals;
        e["unknown"] = unk;
        e["cadence_subtype"] = b.cadenceSubtype.empty() ? Json() : Json(b.cadenceSubtype);
        bs.push(std::move(e));
    }
    j["boundaries"] = bs;
    Json song = Json::object();
    for (const auto& [id, v] : r.song) {
        Json e = Json::object();
        e["value"] = v.unknown ? Json() : Json(v.value);
        e["raw"] = v.unknown ? Json() : Json(v.raw);
        e["unknown"] = v.unknown;
        e["reason"] = v.reason;
        e["defined"] = v.defined;
        song[id] = e;
    }
    j["song"] = song;
    if (r.key) {
        Json k = Json::object();
        k["tonic"] = r.key->tonic;
        k["scale"] = r.key->scale;
        j["key"] = k;
    } else {
        j["key"] = Json();
    }
    j["cadence_scope"] = r.cadenceScope;
    Json flags = Json::array();
    for (const auto& f : r.cadenceScopeFlags) flags.push(Json(f));
    j["cadence_scope_flags"] = flags;
    j["consumer_rule"] = kConsumerRule;
    j["cadence_theory"] = kSeamCadenceTheory;
    j["cadence_quantisation_guard"] = theory::kQuantisationGuardV2;
    j["cadence_voice_separation"] = theory::kVoiceSeparationSep1;
    Json tracks = Json::array();
    for (const auto& t : r.scoredTracks) {
        Json e = Json::object();
        e["index"] = t.index;
        e["name"] = t.name;
        e["notes"] = t.notes;
        e["identity_sha256"] = t.identitySha256;
        e["notes_sha256"] = t.notesSha256;
        tracks.push(std::move(e));
    }
    Json scored = Json::object();
    scored["tracks"] = tracks;
    scored["identity_sha256"] = r.scoredIdentitySha256;
    scored["notes_sha256"] = r.scoredNotesSha256;
    scored["identity_rule"] = "per track, notes in onset order (stable); identity = sha256 of the pitch sequence, notes = sha256 of start:duration:pitch:velocity lines";
    j["scored_notes"] = scored;
    return j;
}

namespace detail {

namespace {
MetricSpec seamSpec(std::string id, std::string formula, std::string units, std::string direction, double lo, double hi,
                    std::string overlap) {
    MetricSpec s;
    s.id = std::move(id);
    s.category = MetricCategory::LongForm;
    s.family = "seam";
    s.version = s.id == kCadence ? 2 : 1;  // cadence v2: PAC, IAC, HC only (deviation 1)
    s.baseline = false;
    s.kind = MetricKind::Descriptor;
    s.formula = std::move(formula) +
                "; boundaries = distinct section start ticks after tick 0; song raw = mean over the boundaries where it is defined "
                "(frozen contract docs/lab/engineering/rounds/round6/contracts/seam-metrics.md)";
    s.units = std::move(units);
    s.direction = std::move(direction);
    s.targetLow = lo;
    s.targetHigh = hi;
    s.scope = "song (section boundaries)";
    s.confidence = "min(1, defined boundaries / 4)";
    s.unknownWhen = "no section boundary (no_boundary) or no boundary where the value is defined (no_defined_boundary)";
    s.overlap = std::move(overlap);
    s.fixture = "tests/r6/seams/seam_metrics_check.cpp worked example, no-boundary, no-melody and percussion fixtures; the 24 R6-004 songs";
    return s;
}
}  // namespace

std::vector<MetricSpec> seamSpecs() {
    return {
        seamSpec(kPitchJump, "per boundary B: abs(pitch of the first melody note in [B, end of the section after) - pitch of the last melody note in [start of the section before, B)); normalised min(1, raw / 12)",
                 "semitones", "a larger melodic leap across the section boundary (descriptor; no sourced target band)", 0.0, 1.0, "shared-input: interval.mean_abs, interval.leap_ratio"),
        seamSpec(kDensity, "per boundary B: abs(a - b) / max(a, b), b and a = note onsets of all tracks per quarter note in the bar holding B - 1 and in the bar holding B",
                 "ratio 0..1", "a larger change of onset density across the boundary (descriptor; no sourced target band)", 0.0, 1.0, "independent"),
        seamSpec(kContinuity, "per boundary B: Jaccard similarity of the pitch-class sets of pitched notes sounding in [B - Q, B) and [B, B + Q), Q = one quarter note",
                 "similarity 0..1", "more pitch classes shared across the boundary", 0.0, 1.0, "independent"),
        seamSpec(kCadence, "per boundary B: 1 when the MG-753 realised-notes cadence checker (theory v1, MG-736 notes_only key) finds an authentic or half cadence (PAC, IAC or HC) at the phrase end of the section that ends at B, 0 for PC, DC or none; unknown with the checker's not-applicable reason",
                 "share of boundaries", "more section ends close with an authentic or half cadence (realised notes)", 0.0, 1.0, "shared-input: harmony.cadence_strength"),
        seamSpec(kLongNote, "per boundary B: 1 when the last melody note before B lasts at least 1.25 quarter notes, else 0",
                 "share of boundaries", "more section ends close on a long melody note (by_construction for the MG-760 arm)", 0.0, 1.0, "shared-input: seam.pitch_jump"),
        seamSpec(kTonic, "per boundary B: 1 when the last melody note before B has the tonic pitch class of the notes_only key (MG-736), else 0",
                 "share of boundaries", "more section ends close on the tonic (by_construction for the MG-760 arm)", 0.0, 1.0, "shared-input: seam.closing_long_note"),
    };
}

std::vector<MetricValue> computeSeamMetrics(const Composition& c) {
    if (core::guardMetricFamily("seam")) return {};  // MG-1146: a denied family is never computed in a GEN tool call

    const auto specs = seamSpecs();
    const SeamReport r = seamReport(c);
    std::vector<MetricValue> out;
    for (const auto& s : specs) {
        const auto& v = r.song.at(s.id);
        std::string per;
        for (const auto& b : r.boundaries) {
            per += per.empty() ? "" : "; ";
            per += "bar " + std::to_string(b.bar) + ": ";
            auto it = b.values.find(s.id);
            if (it != b.values.end()) {
                per += num(it->second);
                if (s.id == kCadence) per += " (" + b.cadenceSubtype + ")";
            } else {
                per += b.unknown.at(s.id);
            }
        }
        const std::string scope = r.cadenceScope.empty() ? std::string() : "; cadence scope " + r.cadenceScope;
        if (v.unknown) {
            out.push_back(unknownValue(s, v.reason + (per.empty() ? std::string() : "; per boundary: " + per) + scope));
        } else {
            out.push_back(knownValue(s, v.raw, v.value, confidenceFor(std::size_t(v.defined), 4),
                                     std::to_string(r.boundaries.size()) + " boundaries, " + std::to_string(v.defined) +
                                         " defined; per boundary: " + per + scope));
        }
    }
    return out;
}

}  // namespace detail

}  // namespace mg::analysis
