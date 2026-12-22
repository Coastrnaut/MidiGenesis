// MG-921 core.r7_seam_table and core.r7_seam_table_mg766_null: the core port of E17's per-seed record
// (midigenesis/analysis/seam_table.h) on a small inline MGL plan compiled in process (development input written here).
// r7_seam_table_check rows:
//  - one row per section boundary (3 sections -> 2 rows), each with index, section pair, subtype, hit (1 only for PAC,
//    IAC, HC), defined (subtype not null);
//  - the density step of each row equals the step recomputed here from the song's notes (onsets with duration > 0 per
//    quarter note in the 4/4 bar holding the boundary and the bar before it; T1: an independent count, not the SMF
//    view), signed and absolute;
//  - the realisation checks: humanize off and groove 0 give assert_ok, smf_notes_match and identity "holds by
//    construction"; a humanised or grooved realisation fails assert_ok and is "computed"; a default realisation whose
//    pitches differ fails identity_same (E17 voids the song);
//  - summary: rate = hits / n, undefined = undefined / n;
//  - sep/1 is read from cadence_voice_separation (chore C21);
//  - the record is the same on a second call (determinism).
// r7_seam_table_mg766_null: a boundary-aware record has mg766_differs null with the C14 reason and transition_counts null,
// never false; a default record has both null.
// Usage: r7_seam_table_check | r7_seam_table_mg766_null. Prints "<name>: OK". Offline; reads no file.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/analysis/seam_table.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace {

using namespace mg;

int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
        ++g_fail;
    }
}

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Seam Table Check\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n"
    "SECTION A 4 BARS { TYPE VERSE; ENERGY 0.4; HARMONY a }\n"
    "SECTION B 4 BARS { TYPE CHORUS; ENERGY 0.8; HARMONY b }\n"
    "SECTION C 4 BARS { TYPE VERSE; ENERGY 0.5; HARMONY a }\n"
    "HARMONY a { I | IV | V | I }\nHARMONY b { vi | IV | V | V }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }\n"
    "TRACK KEYS { ENGINE comp_broken; ROLE PIANO; REGISTER C3..C5 }\n"
    "TRACK LEAD { ENGINE motif_repetition; ROLE LEAD; REGISTER C4..C5 }\n";

std::optional<Composition> compilePlan(gen::EngineMode mode) {
    auto r = mgl::parseAny(kPlan);
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = 7;
    o.engineMode = mode;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

// onsets (duration > 0) per quarter note in the 4/4 bar holding `tick`
double densityAt(const Composition& c, long long tick, int ppq) {
    const long long bar = 4LL * ppq;
    const long long start = (std::max(tick, 0LL) / bar) * bar;
    long long n = 0;
    for (const auto& t : c.tracks)
        for (const auto& nt : t.notes)
            if (nt.duration > 0 && nt.start >= start && nt.start < start + bar) ++n;
    return static_cast<double>(n) / 4.0;
}

analysis::SeamTableRealisation realisation(const Composition& c, const Composition& d, const char* mode) {
    analysis::SeamTableRealisation r;
    r.seed = 7;
    r.engineMode = mode;
    r.scored = &c;
    r.userDefault = &d;
    return r;
}

}  // namespace

MG_TEST_MAIN(r7_seam_table_check) {
    const auto song = compilePlan(gen::EngineMode::Default);
    expect(song.has_value(), "the plan compiles");
    if (!song) return 1;
    const int ppq = song->timeMap.ppq();
    const Json rec = analysis::seamTableRecord(realisation(*song, *song, "default"));
    expect(rec["schema"].asString() == "mg.seam_table/1" && rec["seed"].asInt() == 7, "schema and seed");
    const auto& rows = rec["boundaries"].asArray();
    expect(rows.size() == 2, "3 sections give 2 boundary rows");
    long long hits = 0, undefinedN = 0;
    for (const auto& row : rows) {
        const Json& sub = row["subtype"];
        const bool hit = sub.isString() && (sub.asString() == "PAC" || sub.asString() == "IAC" || sub.asString() == "HC");
        expect(row["hit"].asInt() == (hit ? 1 : 0), "hit is 1 only for PAC, IAC, HC");
        expect(row["defined"].asBool() == !sub.isNull(), "defined = subtype not null");
        expect(row.contains("section_before") && row.contains("section_after") && row.contains("pitch_jump_semitones") &&
                   row.contains("harmonic_continuity"),
               "row fields");
        hits += hit ? 1 : 0;
        undefinedN += sub.isNull() ? 1 : 0;
    }
    // density steps against an independent count on the song's notes (boundaries at bars 4 and 8)
    for (std::size_t k = 0; k < rows.size(); ++k) {
        const long long tick = static_cast<long long>(4 * (k + 1)) * 4 * ppq;
        const double a = densityAt(*song, tick, ppq), b = densityAt(*song, tick - 1, ppq);
        const Json& s = rows[k]["density_step_signed"];
        expect(!s.isNull() && std::fabs(s.asDouble() - (a - b)) < 1e-12, "density_step_signed equals the independent count at boundary " + std::to_string(k));
        expect(!rows[k]["density_step_abs"].isNull() && std::fabs(rows[k]["density_step_abs"].asDouble() - std::fabs(a - b)) < 1e-12, "density_step_abs");
    }
    expect(rec["density_problems"].size() == 0, "no density problem (SMF and seam report agree)");
    expect(rec["assert_ok"].asBool() && rec["smf_notes_match"].asBool() && rec["identity_same"].asBool(), "realisation checks hold");
    expect(rec["identity_check"].asString() == "holds by construction", "identity holds by construction");
    expect(rec["realisation"]["humanize"].asString() == "off" && rec["realisation"]["groove"].asInt() == 0, "realisation block");
    expect(rec["sep1"].asBool(), "sep/1 read from cadence_voice_separation (C21)");
    const double n = static_cast<double>(rows.size());
    expect(rec["summary"]["rate"].asDouble() == static_cast<double>(hits) / n && rec["summary"]["undefined"].asDouble() == static_cast<double>(undefinedN) / n &&
               rec["summary"]["n"].asInt() == 2,
           "summary rate and undefined share");
    expect(rec["smf_sha256"].isString() && rec["smf_sha256"].asString().size() == 64, "smf sha256");
    expect(analysis::seamTableRecord(realisation(*song, *song, "default")).dump() == rec.dump(), "deterministic record");

    auto humanised = realisation(*song, *song, "default");
    humanised.humanizeOff = false;
    const Json h = analysis::seamTableRecord(humanised);
    expect(!h["assert_ok"].asBool() && h["identity_check"].asString() == "computed", "a humanised realisation fails assert_ok");
    auto grooved = realisation(*song, *song, "default");
    grooved.groove = 30;
    expect(!analysis::seamTableRecord(grooved)["assert_ok"].asBool(), "a grooved realisation fails assert_ok");

    Composition other = *song;
    for (auto& t : other.tracks)
        if (!t.notes.empty()) {
            t.notes.front().pitch = t.notes.front().pitch < 127 ? t.notes.front().pitch + 1 : 126;
            break;
        }
    const Json v = analysis::seamTableRecord(realisation(*song, other, "default"));
    expect(!v["identity_same"].asBool() && v["identity_check"].asString() == "computed", "a default realisation with other pitches is not identical (void)");

    if (g_fail) {
        std::fprintf(stderr, "r7_seam_table_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("r7_seam_table_check: OK\n");
    return 0;
}

MG_TEST_MAIN(r7_seam_table_mg766_null) {
    const auto ba = compilePlan(gen::EngineMode::BoundaryAware);
    const auto df = compilePlan(gen::EngineMode::Default);
    expect(ba.has_value() && df.has_value(), "the plan compiles in both modes");
    if (!ba || !df) return 1;
    const Json b = analysis::seamTableRecord(realisation(*ba, *ba, "boundary-aware"));
    expect(b["mg766_differs"].isNull(), "boundary-aware: mg766_differs is null (C14), never false");
    expect(b["mg766_reason"].isString() && b["mg766_reason"].asString() == "no transition-off mode and no transition_counts on this build",
           "boundary-aware: the C14 reason");
    expect(b["transition_counts"].isNull(), "transition_counts null (never read as zero)");
    const Json d = analysis::seamTableRecord(realisation(*df, *df, "default"));
    expect(d["mg766_differs"].isNull() && d["mg766_reason"].isNull(), "default: no MG-766 check");
    if (g_fail) {
        std::fprintf(stderr, "r7_seam_table_mg766_null: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("r7_seam_table_mg766_null: OK\n");
    return 0;
}

// ---- MG-3356 (DRAFT-01): seam row attribution ----
// mg3356_seam_attribution attribution | planted-swap | planted-guess
// A hand-built song (480 ppq, 4/4): sections A (bars 1-2), B (3-4), C (5-6). "Lead A" plays bars 1-2 and ends on 72,
// "Lead B" plays bars 3-4 and starts on 60, "Drums" plays 16 onsets in bar 2 and 4 onsets in each later bar; C has no
// melody. Expected rows: boundary 0 (bar 3) jump 12 from Lead A to Lead B, density track Drums -3, audition 2..3;
// boundary 1 (bar 5) no jump, density track Lead B -0.5, audition 4..5. The planted modes put a fault into the rows read
// here and must fail.
namespace {

Composition attributionSong() {
    Composition c;
    c.sections = {{"A", "verse", 0, 2}, {"B", "chorus", 2, 2}, {"C", "outro", 4, 2}};
    const Tick bar = 1920, q = 480;
    Track a{};
    a.name = "Lead A";
    a.role = TrackRole::Lead;
    a.channel = 0;
    for (Tick t = 0; t < 2 * bar; t += 2 * q) a.notes.push_back({0, t, q, t + 2 * q >= 2 * bar ? 72 : 67, 90});
    Track b{};
    b.name = "Lead B";
    b.role = TrackRole::Lead;
    b.channel = 1;
    for (Tick t = 2 * bar; t < 4 * bar; t += 2 * q) b.notes.push_back({0, t, q, t == 2 * bar ? 60 : 64, 90});
    Track d{};
    d.name = "Drums";
    d.role = TrackRole::Drums;
    d.channel = 9;
    for (Tick t = bar; t < 2 * bar; t += q / 4) d.notes.push_back({0, t, q / 8, 36, 100});
    for (Tick t = 2 * bar; t < 6 * bar; t += q) d.notes.push_back({0, t, q / 8, 36, 100});
    c.tracks = {a, b, d};
    return c;
}

std::string str(const Json& j) { return j.isString() ? j.asString() : std::string("null"); }
double numOr(const Json& j, double fallback) { return j.isInt() ? static_cast<double>(j.asInt()) : (j.type() == Json::Type::Double ? j.asDouble() : fallback); }

}  // namespace

MG_TEST_MAIN_ARGS(mg3356_seam_attribution, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "attribution";
    const Composition song = attributionSong();
    Json rec = analysis::seamTableRecord(realisation(song, song, "default"));
    Json rows = rec["boundaries"];
    if (!rows.isArray() || rows.asArray().size() != 2) {
        std::fprintf(stderr, "FAIL: two boundary rows expected, got %s\n", rows.dump().c_str());
        return 1;
    }
    if (mode == "planted-swap") {  // the from and to tracks swapped
        Json r0 = rows.asArray()[0];
        const Json from = r0["pitch_jump_from_track"];
        r0["pitch_jump_from_track"] = r0["pitch_jump_to_track"];
        r0["pitch_jump_to_track"] = from;
        Json fixed = Json::array();
        fixed.push(r0);
        fixed.push(rows.asArray()[1]);
        rows = fixed;
    } else if (mode == "planted-guess") {  // a track named although the jump is unknown
        Json r1 = rows.asArray()[1];
        r1["pitch_jump_from_track"] = "Lead B";
        Json fixed = Json::array();
        fixed.push(rows.asArray()[0]);
        fixed.push(r1);
        rows = fixed;
    } else if (mode != "attribution") {
        std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
        return 2;
    }
    const Json r0 = rows.asArray()[0];
    const Json r1 = rows.asArray()[1];
    // US1: the pitch-jump tracks
    expect(numOr(r0["pitch_jump_semitones"], -1) == 12, "row 0 jump is 12 (got " + r0["pitch_jump_semitones"].dump() + ")");
    expect(str(r0["pitch_jump_from_track"]) == "Lead A" && str(r0["pitch_jump_to_track"]) == "Lead B" && str(r0["pitch_jump_attribution"]) == "reproduced",
           "row 0 names Lead A -> Lead B, reproduced (got " + str(r0["pitch_jump_from_track"]) + " -> " + str(r0["pitch_jump_to_track"]) + ", " +
               str(r0["pitch_jump_attribution"]) + ")");
    expect(r1["pitch_jump_semitones"].isNull(), "row 1 jump unknown (no melody after)");
    expect(r1["pitch_jump_from_track"].isNull() && r1["pitch_jump_to_track"].isNull() && str(r1["pitch_jump_attribution"]) == "no_jump",
           "row 1 names no track, no_jump");
    // US2: the density track and its sign
    expect(str(r0["density_step_track"]) == "Drums" && std::fabs(numOr(r0["density_step_track_signed"], 0) + 3.0) < 1e-9,
           "row 0 density track Drums -3 (got " + str(r0["density_step_track"]) + " " + r0["density_step_track_signed"].dump() + ")");
    expect(str(r1["density_step_track"]) == "Lead B" && std::fabs(numOr(r1["density_step_track_signed"], 0) + 0.5) < 1e-9,
           "row 1 density track Lead B -0.5 (got " + str(r1["density_step_track"]) + " " + r1["density_step_track_signed"].dump() + ")");
    // the per-track changes sum to the row's step: row 0 = Lead A -0.5 + Lead B +0.5 + Drums -3
    expect(std::fabs(numOr(r0["density_step_signed"], 99) + 3.0) < 1e-9, "row 0 density_step_signed -3 (got " + r0["density_step_signed"].dump() + ")");
    // US3: audition bars
    expect(numOr(r0["audition_from_bar"], 0) == 2 && numOr(r0["audition_to_bar"], 0) == 3, "row 0 audition bars 2..3");
    expect(numOr(r1["audition_from_bar"], 0) == 4 && numOr(r1["audition_to_bar"], 0) == 5, "row 1 audition bars 4..5");
    // the attribution never names a track on a guess
    for (const Json* r : {&r0, &r1})
        if (str((*r)["pitch_jump_attribution"]) != "reproduced")
            expect((*r)["pitch_jump_from_track"].isNull() && (*r)["pitch_jump_to_track"].isNull(), "no track named without a reproduced jump");
    if (g_fail) {
        std::fprintf(stderr, "mg3356_seam_attribution: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("mg3356_seam_attribution: OK\n");
    return 0;
}
