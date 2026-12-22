// MG-921 (Round 7 G4): E17's per-boundary seam rows and realisation checks (midigenesis/analysis/seam_table.h).
// Port of scripts/experiments/e17/analysis.py `realise` (one record), `boundary_rows`, `density`, `bar_of` (via the
// SMF view, smf_view.h) and `seed_values`; float sums follow CPython 3.12 `sum` (py_sum.h). Qt-free.
#include "midigenesis/analysis/seam_table.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/py_sum.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/analysis/smf_view.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::analysis {

namespace {

const char* const kHits[] = {"PAC", "IAC", "HC"};
const char* const kSecondaries[] = {"pitch_jump_semitones", "density_step_signed", "density_step_abs", "harmonic_continuity"};

// Python repr of a float (the density problem text): shortest round trip, ".0" for integral values.
std::string pyRepr(double v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    std::string s = Json(v).dump();
    if (s.find_first_of(".eE") == std::string::npos) s += ".0";
    return s;
}
std::string pyRepr(const std::optional<double>& v) { return v ? pyRepr(*v) : std::string("None"); }

// The snapshot's realisation notes_sha256 (studio realisationJson): per track, notes stable-sorted by onset, lines
// start:duration:pitch:velocity; the sha256 of the per-track hashes, one per line.
std::string realisationNotesSha256(const Composition& score) {
    std::string all;
    for (const auto& t : score.tracks) {
        std::vector<Note> notes = t.notes;
        std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        std::string lines;
        for (const auto& n : notes)
            lines += std::to_string(n.start) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ":" + std::to_string(n.velocity) + "\n";
        all += sha256Hex(lines) + "\n";
    }
    return sha256Hex(all);
}

bool isNumber(const Json& j) { return j.isInt() || j.type() == Json::Type::Double; }
double num(const Json& j) { return j.isInt() ? static_cast<double>(j.asInt()) : j.asDouble(); }

// e17 density: onsets of every note with duration > 0 per quarter note in the bar holding `tick` and in the bar
// holding tick - 1.
std::pair<double, double> density(const smfview::SmfView& v, long long boundaryTick) {
    double out[2] = {0.0, 0.0};
    const long long ts[2] = {boundaryTick, boundaryTick - 1};
    for (int k = 0; k < 2; ++k) {
        const auto [start, length] = smfview::barOf(std::max(ts[k], 0LL), v.ppq, v.metres);
        long long n = 0;
        for (const auto& nt : v.notes)
            if (nt.duration > 0 && start <= nt.onset && nt.onset < start + length) ++n;
        out[k] = static_cast<double>(n) / (static_cast<double>(length) / static_cast<double>(v.ppq));
    }
    return {out[0], out[1]};
}

// MG-3356: the track of a melody note (first melody track, score order, holding a note with that start and pitch).
std::string melodyTrackOf(const Composition& c, const std::vector<std::string>& melodyTracks, const Note& n) {
    for (const auto& t : c.tracks) {
        if (std::find(melodyTracks.begin(), melodyTracks.end(), t.name) == melodyTracks.end()) continue;
        for (const auto& m : t.notes)
            if (m.start == n.start && m.pitch == n.pitch) return t.name.empty() ? roleName(t.role) : t.name;
    }
    return {};
}

// MG-3356: the pitch-jump attribution of the boundary at tick B, with the seam metric's own rule (frozen metric_seam.cpp:
// the section before B is the latest one starting before B, the section after B the first declared one starting at B;
// last melody onset in [before.start, B), first in [B, after.end)). Accepted only when it reproduces the reported jump.
void pitchJumpAttribution(const Composition& c, Tick B, const Json& reported, Json& row) {
    row["pitch_jump_from_track"] = Json();
    row["pitch_jump_to_track"] = Json();
    if (!isNumber(reported)) { row["pitch_jump_attribution"] = "no_jump"; return; }
    Tick beforeStart = 0, afterEnd = B;
    bool haveBefore = false, haveAfter = false;
    for (const auto& s : c.sections) {
        const Tick st = c.timeMap.barToTick(s.startBar);
        if (st < B && (!haveBefore || st > beforeStart)) { beforeStart = st; haveBefore = true; }
        if (st == B && !haveAfter) { afterEnd = c.timeMap.barToTick(s.startBar + s.bars); haveAfter = true; }
    }
    const auto melody = melodyNotes(c);
    const Note* last = nullptr;
    const Note* first = nullptr;
    for (const auto& n : melody) {
        if (n.start >= beforeStart && n.start < B && (!last || n.start >= last->start)) last = &n;
        if (n.start >= B && n.start < afterEnd && (!first || n.start < first->start)) first = &n;
    }
    const auto names = melodySource(c).tracks;
    const std::string from = last ? melodyTrackOf(c, names, *last) : std::string();
    const std::string to = first ? melodyTrackOf(c, names, *first) : std::string();
    if (!last || !first || from.empty() || to.empty() || std::fabs(std::abs(first->pitch - last->pitch) - num(reported)) > 1e-9) {
        row["pitch_jump_attribution"] = "not_reproduced";
        return;
    }
    row["pitch_jump_from_track"] = from;
    row["pitch_jump_to_track"] = to;
    row["pitch_jump_attribution"] = "reproduced";
}

// MG-3356: the track whose onsets per quarter changed most between the bar before B and the bar holding B (the bars of
// density()); SMF track i + 1 is score track i (the conductor comes first). Ties go to the earlier track.
void densityAttribution(const Composition& c, const smfview::SmfView& v, long long boundaryTick, Json& row) {
    std::vector<double> step(c.tracks.size(), 0.0);
    const long long ts[2] = {boundaryTick, boundaryTick - 1};
    for (int k = 0; k < 2; ++k) {
        const auto [start, length] = smfview::barOf(std::max(ts[k], 0LL), v.ppq, v.metres);
        const double quarters = static_cast<double>(length) / static_cast<double>(v.ppq);
        for (const auto& nt : v.notes) {
            const int ti = nt.track - 1;
            if (ti < 0 || ti >= static_cast<int>(step.size())) continue;
            if (nt.duration > 0 && start <= nt.onset && nt.onset < start + length) step[ti] += (k == 0 ? 1.0 : -1.0) / quarters;
        }
    }
    int best = -1;
    for (std::size_t i = 0; i < step.size(); ++i)
        if (std::fabs(step[i]) > 1e-12 && (best < 0 || std::fabs(step[i]) > std::fabs(step[best]) + 1e-12)) best = static_cast<int>(i);
    if (best < 0) { row["density_step_track"] = Json(); row["density_step_track_signed"] = Json(0.0); return; }
    const auto& t = c.tracks[best];
    row["density_step_track"] = t.name.empty() ? roleName(t.role) : t.name;
    row["density_step_track_signed"] = Json(step[best]);
}

Json boundaryRows(const Composition& score, const Json& seams, const std::string& smfBytes, std::vector<std::string>& problems) {
    std::optional<smfview::SmfView> view;
    if (!smfBytes.empty()) {
        auto r = smfview::readSmf(smfBytes);
        if (r.ok()) view = r.value();
    }
    Json rows = Json::array();
    static const JsonArray kNone;
    for (const auto& b : seams["boundaries"].isArray() ? seams["boundaries"].asArray() : kNone) {
        const Json& values = b["values"];
        const Json& sub = b["cadence_subtype"];
        bool hit = false;
        if (sub.isString())
            for (const char* h : kHits) hit = hit || sub.asString() == h;
        Json row = Json::object();
        row["index"] = b["index"];
        row["section_before"] = b["section_before"];
        row["section_after"] = b["section_after"];
        row["subtype"] = sub;
        row["hit"] = Json(static_cast<std::int64_t>(hit ? 1 : 0));
        row["defined"] = Json(!sub.isNull());
        // MG-3083: what a reader sees at the section end. Study E17 reads "subtype", so its "none" and null stay there.
        row["bar"] = b["bar"];
        row["cadence"] = sub.isString() && sub.asString() != "none" ? sub : Json("undefined");
        row["pitch_jump_semitones"] = values["seam.pitch_jump"];
        row["harmonic_continuity"] = values["seam.harmonic_continuity"];
        row["density_step_signed"] = Json();
        row["density_step_abs"] = Json();
        if (view && b["tick"].isInt()) {
            const auto [a, bb] = density(*view, b["tick"].asInt());
            const double mx = std::max(a, bb);
            const std::optional<double> rel = mx > 0 ? std::optional<double>(std::fabs(a - bb) / mx) : std::nullopt;
            const Json& reported = values["seam.density_step"];
            if (!reported.isNull() && (!rel || std::fabs(*rel - num(reported)) > 1e-9)) {
                problems.push_back("boundary " + b["index"].dump() + ": density from the SMF " + pyRepr(rel) + " != reported " +
                                   (isNumber(reported) ? pyRepr(num(reported)) : reported.dump()));
            } else {
                row["density_step_signed"] = Json(a - bb);
                row["density_step_abs"] = Json(std::fabs(a - bb));
            }
        }
        // MG-3356 (DRAFT-01): attribution and audition bars; added fields only, the ones above are unchanged
        if (b["tick"].isInt()) pitchJumpAttribution(score, b["tick"].asInt(), values["seam.pitch_jump"], row);
        else { row["pitch_jump_from_track"] = Json(); row["pitch_jump_to_track"] = Json(); row["pitch_jump_attribution"] = "no_jump"; }
        if (view && !row["density_step_signed"].isNull()) densityAttribution(score, *view, b["tick"].asInt(), row);
        else { row["density_step_track"] = Json(); row["density_step_track_signed"] = Json(); }
        const std::int64_t bar = b["bar"].isInt() ? b["bar"].asInt() : 1;
        row["audition_from_bar"] = Json(std::max<std::int64_t>(1, bar - 1));
        row["audition_to_bar"] = Json(bar);
        rows.push(std::move(row));
    }
    return rows;
}

// e17 seed_values: the primary rate, the undefined share and the secondary means (defined values only).
Json seedValues(const Json& rows) {
    const auto& rs = rows.asArray();
    const std::size_t n = rs.size();
    long long hits = 0, undefinedN = 0;
    for (const auto& r : rs) {
        hits += r["hit"].asInt();
        undefinedN += r["defined"].asBool() ? 0 : 1;
    }
    Json out = Json::object();
    out["rate"] = n ? Json(static_cast<double>(hits) / static_cast<double>(n)) : Json();
    out["undefined"] = n ? Json(static_cast<double>(undefinedN) / static_cast<double>(n)) : Json();
    out["hits"] = Json(static_cast<std::int64_t>(hits));
    out["undefined_n"] = Json(static_cast<std::int64_t>(undefinedN));
    out["n"] = Json(static_cast<std::uint64_t>(n));
    for (const char* k : kSecondaries) {
        PySum s;
        std::size_t m = 0;
        for (const auto& r : rs)
            if (!r[k].isNull()) {
                s.add(num(r[k]));
                ++m;
            }
        out[k] = m ? Json(s.value() / static_cast<double>(m)) : Json();
    }
    return out;
}

std::vector<std::string> trackIdentities(const Json& scored) {
    std::vector<std::string> out;
    if (scored["tracks"].isArray())
        for (const auto& t : scored["tracks"].asArray()) out.push_back(t["identity_sha256"].isString() ? t["identity_sha256"].asString() : std::string());
    return out;
}

}  // namespace

Json seamTableRecord(const SeamTableRealisation& r) {
    const Composition& score = *r.scored;
    const Composition& dflt = r.userDefault ? *r.userDefault : *r.scored;
    midi::SmfExportReport smfReport;
    const auto smf = midi::writeSmf(midi::compositionToSmf(score, midi::SmfExportVersion::V3, &smfReport));
    const std::string smfBytes(smf.begin(), smf.end());
    const Json seams = seamReportToJson(seamReport(score));
    const Json seamsDefault = seamReportToJson(seamReport(dflt));
    const Json& scored = seams["scored_notes"];
    const Json& scoredDefault = seamsDefault["scored_notes"];
    const std::string snapNotes = realisationNotesSha256(score);
    const bool unhumanised = r.humanizeOff && r.groove == 0;

    Json realisation = Json::object();
    realisation["source"] = "mgl_plan";
    realisation["seed"] = Json(static_cast<std::uint64_t>(r.seed));
    realisation["engine_mode"] = r.engineMode;
    realisation["humanize"] = r.humanizeOff ? "off" : "on";
    realisation["groove"] = Json(static_cast<std::int64_t>(r.groove));
    realisation["notes_sha256"] = snapNotes;

    const auto ids = trackIdentities(scored);
    const bool identity = ids == trackIdentities(scoredDefault) && !ids.empty();
    const bool hasNotes = scored["notes_sha256"].isString() && !scored["notes_sha256"].asString().empty();
    std::vector<std::string> problems;

    Json rec = Json::object();
    rec["schema"] = kSeamTableSchema;
    rec["seed"] = Json(static_cast<std::uint64_t>(r.seed));
    rec["engine_mode"] = r.engineMode;
    rec["realisation"] = realisation;
    rec["smf_sha256"] = smfBytes.empty() ? Json() : Json(sha256Hex(smfBytes));
    // per call: realisation = seed S, humanize off, groove 0 (the scored and the default realisation), scored notes hashed
    rec["assert_ok"] = Json(unhumanised && hasNotes);
    rec["notes_sha256"] = scored["notes_sha256"];
    rec["smf_notes_match"] = Json(hasNotes && scored["notes_sha256"].asString() == snapNotes);
    rec["identity_same"] = Json(identity);
    rec["overlap_rewrites"] = Json(static_cast<std::uint64_t>(smfReport.rewrites.size()));
    rec["identity_check"] = unhumanised && identity ? "holds by construction" : "computed";
    rec["scope"] = seams["cadence_scope"];
    rec["default_scope"] = seamsDefault["cadence_scope"];
    // sep/1 (MG-890, chore C21): the seam report names its voice separation `cadence_voice_separation`
    bool sep1 = seams["cadence_voice_separation"].isString() && seams["cadence_voice_separation"].asString() == "sep/1";
    if (seams["cadence_scope_flags"].isArray())
        for (const auto& f : seams["cadence_scope_flags"].asArray()) sep1 = sep1 || (f.isString() && f.asString() == "sep/1");
    rec["sep1"] = Json(sep1);
    rec["boundaries"] = boundaryRows(score, seams, smfBytes, problems);
    Json metrics = Json::object();
    const Json report = registryReportToJson(registryReport(score));
    for (const auto& m : report["metrics"].asArray()) {
        const std::string id = m["id"].isString() ? m["id"].asString() : std::string();
        if (id.rfind("seam.", 0) == 0 || m["unknown"].asBool() || !isNumber(m["value"])) continue;
        metrics[id] = m["value"];
    }
    rec["metrics"] = metrics;
    rec["transition_counts"] = Json();  // no analysis output carries transition_counts on this build (never read as zero)
    Json trackNotes = Json::object();
    if (scored["tracks"].isArray())
        for (const auto& t : scored["tracks"].asArray()) trackNotes[t["name"].isString() ? t["name"].asString() : t["name"].dump()] = t["notes_sha256"];
    rec["track_notes"] = trackNotes;
    bool fallback = false;
    for (const auto& w : r.warnings) fallback = fallback || (w.find("mgl.compile.engine_fallback") != std::string::npos && w.find("TRANSITION") != std::string::npos);
    rec["transition_fallback"] = Json(fallback);
    Json probs = Json::array();
    for (const auto& p : problems) probs.push(Json(p));
    rec["density_problems"] = probs;
    rec["mg766_differs"] = Json();
    rec["mg766_reason"] = r.engineMode == "boundary-aware" ? Json(kSeamTableNoMg766Check) : Json();
    rec["summary"] = seedValues(rec["boundaries"]);
    return rec;
}

}  // namespace mg::analysis
