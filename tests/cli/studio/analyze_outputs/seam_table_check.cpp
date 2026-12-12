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
