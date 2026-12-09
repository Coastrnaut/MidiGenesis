// research.r6_e17 (MG-785, R6-055; MG-976 Round 7 HD): the E17 seam baseline analysis, fixture-fed. Converted from
// tests/r6/e17/test_e17.py (assertion map specs/976-*/evidence/test_e17.assertion-map.md). Every planted case of the old
// simulated studio (the base case, a density mismatch, contrary and null, the B1 definability confound, M4a, another
// seed, notes mismatch, a note-identity void, a failed seed and a failed song, MG-766 counts and a transition-off mode,
// no transition_counts with and without the strategy catalog and with plans naming transition engines, the sep/1 cases,
// an empty transition_counts, the route and seed refusals and the exploratory variant set) is a recorded run folder
// built from tests/r6/e17/recorded/ on its planted root (recorded/roots/: the simulator's dev plans, the strategy
// catalog copy and the variant folder) and analysed by `mg_evidence entry analyze --entry E17` as a subprocess; the
// per-realisation records are asked of `entry step --step records`. The replies were recorded through the MG-932
// harness's recorder (tests/r6/e17/test_e17_entry.py Rec) and the step list. No product binary runs for any seam value
// (research binding condition 2026-12-06). Expected values are hand-computed constants (1e-9).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;
namespace fs = std::filesystem;

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }
bool close(double a, double b) { return !std::isnan(a) && std::fabs(a - b) <= 1e-9; }

Envelope runCase(const r7e::Args& a, const std::string& name) { return r7e::rootedEntry(a, "E17", name).run(name, "out"); }

// p-value keys (freeze.P_WORD: p, p_*, *_p) with a number value, as dotted paths.
bool isPWord(const std::string& k) {
    if (k.empty()) return false;
    for (char ch : k)
        if (!(std::isalnum(static_cast<unsigned char>(ch)) || ch == '_')) return false;
    return k == "p" || (k.size() > 2 && k.compare(0, 2, "p_") == 0) || (k.size() > 2 && k.compare(k.size() - 2, 2, "_p") == 0);
}
void pKeys(const mgh::JsonValue& v, const std::string& path, std::vector<std::string>& out) {
    if (v.kind == mgh::JsonValue::Kind::Object) {
        for (const auto& [k, x] : v.members) {
            if (isPWord(k) && x.kind == mgh::JsonValue::Kind::Number) out.push_back(path + k);
            pKeys(x, path + k + ".", out);
        }
    } else if (v.kind == mgh::JsonValue::Kind::Array) {
        for (std::size_t i = 0; i < v.items.size(); ++i) pKeys(v.items[i], path + std::to_string(i) + ".", out);
    }
}
std::vector<std::string> pKeysAt(const Envelope& e, const std::string& ptr) {
    std::vector<std::string> out;
    if (const auto* v = e.at(ptr)) pKeys(*v, "", out);
    return out;
}

std::string secondaryRow(const Envelope& e, const std::string& id) {
    for (std::size_t i = 0; i < e.count("/result/result/secondaries"); ++i) {
        const std::string p = "/result/result/secondaries/" + std::to_string(i);
        if (e.str(p + "/id") == id) return p;
    }
    return std::string();
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.str(c + "VARIANT_SET_SHA256/value") == "aa7fac016fe0e09b1eac2cf5f9847139bfc8ceca3f81ba54dc7b604630db585c",
            "E17-001", "exploratory set hash equals the deviation-log value: " + d.brief());
    r.check(r7e::join(d.strings(c + "SEEDS/value")) == "20261203,20261204,20261205,20261206,20261207" &&
                close(d.num(c + "MDE/value"), 0.55) && close(d.num(c + "MARGIN/value"), 0.05),
            "E17-002", "pinned seeds, MDE and margin");
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e17/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "os"})
        clean = clean && !contains(steps, std::string("\nimport ") + m + "\n") &&
                !contains(steps, std::string("\nimport ") + m + " ") && !contains(steps, std::string("\nfrom ") + m + " ");
    r.check(clean, "E17-180", "no network, process or environment module imported by the step list");
}

void baseBlock(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E17", "base");
    const Envelope res = e.run("base", "base");
    if (!r.check(res.exit == 0, "E17-B00", "base: analyze exit 0: " + res.brief())) return;
    const std::string pb = "primary/";
    r.check(rr(res, "outcome") == "support", "E17-010", "base case supports: " + rr(res, "reason"));
    r.check(close(rn(res, pb + "p_raw"), std::pow(2.0, -20)), "E17-011", "exact one-sided Wilcoxon p = 2^-20: " + rr(res, pb + "p_raw"));
    r.check(close(rn(res, pb + "estimate"), 0.25) && res.integer("/result/result/primary/n_units") == 24, "E17-012",
            "HL shift 0.25 over 24 songs");
    const double lo = rn(res, pb + "interval/0"), hi = rn(res, pb + "interval/1");
    r.check(0.0 <= lo && lo <= hi && hi <= 0.25, "E17-013", "CI in [0, 0.25]");
    r.check(close(rn(res, pb + "by_song/main-01/default"), 0.25) && close(rn(res, pb + "by_song/main-01/boundary-aware"), 0.5),
            "E17-014", "B3: PAC/IAC/HC from the subtype; PC, DC, none and undefined count 0; registry song value ignored");
    r.check(res.integer("/result/result/primary/fallback_sign_counts/positive") == 20 &&
                res.integer("/result/result/primary/fallback_sign_counts/negative") == 0 &&
                res.integer("/result/result/primary/fallback_sign_counts/zeros") == 4,
            "E17-015", "sign-test counts reported");
    // The runner's validation of the result (`mg_evidence result check`, the ported oracle_runner validate).
    if (const auto* result = res.at("/result/result")) {
        auto doc = *result;
        r7e::erase(doc, "/overrides");
        const fs::path f = a.work / "base-result.json";
        mgh::writeBytes(f, r7e::dump(doc));
        const Envelope chk = e.evidence({"result", "check", "--entry", "E17", "--result", f.string(), "--root", a.src.string()});
        r.check(chk.str("/result/outcome") == "valid" && chk.count("/result/problems") == 0, "E17-016",
                "result passes the runner validation: " + chk.brief());
    }
    // The calls (MG-891): every analyze passes --seed S (no --seeds); 240 scored analyses name humanize off, 240 are
    // the default user realisation; 240 unhumanised snapshots; no --humanize on anywhere.
    std::size_t analyses = 0, humOff = 0, defaults = 0, snaps = 0, snapOff = 0, seeded = 0, other = 0;
    bool noSeeds = true, noOn = true;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        const auto* argv = row.find("argv");
        if (!argv || argv->items.size() < 3) continue;
        std::vector<std::string> w;
        for (std::size_t i = 2; i < argv->items.size(); ++i) w.push_back(argv->items[i].text);
        if (w.size() == 1 && w[0] == "--help") continue;
        ++other;
        auto has = [&](const std::string& f) { for (const auto& x : w) if (x == f) return true; return false; };
        auto after = [&](const std::string& f) {
            for (std::size_t i = 0; i + 1 < w.size(); ++i) if (w[i] == f) return w[i + 1];
            return std::string();
        };
        seeded += has("--seed");
        noSeeds = noSeeds && !has("--seeds");
        noOn = noOn && after("--humanize") != "on";
        if (w[0] == "analyze" && has("--engine-mode")) {
            ++analyses;
            if (has("--humanize")) humOff += after("--humanize") == "off";
            else ++defaults;
        }
        if (w[0] == "snapshot") {
            ++snaps;
            snapOff += after("--humanize") == "off" && after("--groove") == "0";
        }
    }
    r.check(analyses == 480 && noSeeds, "E17-020", "every plan analyze passes --seed S (no --seeds)");
    r.check(humOff == 240 && noOn, "E17-021", "scored analyses name humanize off; no --humanize on anywhere");
    r.check(defaults == 240, "E17-022", "one default user realisation per unit (step 6)");
    r.check(other > 0 && seeded == other, "E17-023", "every call passes --seed explicitly");
    r.check(rr(res, "identity_check") == "holds by construction", "E17-024", "step 6 reported");
    r.check(res.integer("/result/result/smf_overlap_rewrites/by_song/main-13") == 20 &&
                res.count("/result/result/smf_overlap_rewrites/by_song") == 1 &&
                res.integer("/result/result/smf_overlap_rewrites/total") == 20 &&
                res.integer("/result/result/smf_overlap_rewrites/units_reported") == 240,
            "E17-025", "shortened same-pitch overlaps counted per song (2 x 5 seeds x 2 modes) and in total");
    r.check(snaps == 240 && snapOff == 240, "E17-026", "M4a: 240 unhumanised snapshots (24 x 5 x 2)");
    r.check(close(rn(res, "definability/undefined_share_shift/estimate"), 0.0) && rr(res, "definability/moved") == "false",
            "E17-027", "undefined share unchanged");
    r.check(close(rn(res, "defined_only/estimate"), 1.0 / 3.0), "E17-028", "defined-only: (2-1)/3 = 1/3");
    r.check(close(rn(res, "bounds/worst_case/estimate"), 0.0) && close(rn(res, "bounds/best_case/estimate"), 0.5),
            "E17-029", "bounds: worst 0.5-0.5 = 0 and best 0.75-0.25 = 0.5 (20 songs)");
    const auto* pairs = res.at("/result/result/sensitivity/without_related_pairs");
    r.check(res.integer("/result/result/sensitivity/result/n_units") == 20 && pairs &&
                r7e::dump(*pairs) == "[[\"main-02\",\"main-03\"],[\"main-13\",\"main-15\"]]",
            "E17-030", "sensitivity row without the related pairs (n = 20)");
    const std::string pj = secondaryRow(res, "E17.secondary.pitch_jump_semitones");
    const std::string hc = secondaryRow(res, "E17.secondary.harmonic_continuity");
    const std::string ds = secondaryRow(res, "E17.secondary.density_step_signed");
    const std::string da = secondaryRow(res, "E17.secondary.density_step_abs");
    const std::string ni = secondaryRow(res, "E17.secondary.noninferiority.m.flow");
    r.check(!pj.empty() && close(res.num(pj + "/estimate"), -2.0), "E17-031", "M6 pitch jump raw semitones -2");
    r.check(!hc.empty() && close(res.num(hc + "/estimate"), 0.1), "E17-032", "harmonic continuity +0.1");
    r.check(!ds.empty() && !da.empty() && close(res.num(ds + "/estimate"), 0.0) && close(res.num(da + "/estimate"), 0.0),
            "E17-033", "density step signed and abs diffs 0");
    const std::string test = pj.empty() ? std::string() : res.str(pj + "/test");
    r.check(test.size() >= 10 && test.compare(test.size() - 9, 9, "two-sided") == 0, "E17-034", "secondaries two-sided");
    r.check(!ni.empty() && close(res.num(ni + "/estimate"), 0.01) && res.str(ni + "/equivalent") == "true", "E17-035",
            "TOST margin 0.05");
    r.check(secondaryRow(res, "E17.secondary.noninferiority.seam.pitch_jump").empty(), "E17-036",
            "seam metrics are not within-section metrics");
    r.check(res.has("/result/result/by_construction/seam.closing_tonic") &&
                res.has("/result/result/by_construction/seam.closing_long_note") &&
                res.has("/result/result/by_construction/seam.density_step"),
            "E17-037", "by_construction labels");
    r.check(res.count("/result/result/mg766_changed") == 0 && contains(rr(res, "attribution"), "R6-200"), "E17-038",
            "MG-766 inactive; R6-200 attribution");
    r.check(rr(res, "exploratory/status") == "not_run", "E17-039", "variant folder missing -> exploratory not_run");
    bool onlyRegistered = true;
    std::string extra;
    for (const auto& k : pKeysAt(res, "/result/result")) {
        bool ok = k == "primary.p_raw";
        if (!ok && k.compare(0, 12, "secondaries.") == 0 && k.size() > 18 && k.compare(k.size() - 6, 6, ".p_raw") == 0) {
            const std::string mid = k.substr(12, k.size() - 18);
            ok = !mid.empty() && mid.find_first_not_of("0123456789") == std::string::npos;
        }
        if (!ok) {
            onlyRegistered = false;
            extra += k + " ";
        }
    }
    r.check(onlyRegistered, "E17-040", "only registered p keys: " + extra);

    // Density from the SMF (step records): a - b per quarter note at every boundary (bar k: (4 + k) / 4 vs (3 + k) / 4).
    const Envelope recs = e.evidence({"entry", "step", "--entry", "E17", "--step", "records", "--run", res.run.string(),
                                      "--mode", "dry"});
    bool density = false;
    for (std::size_t i = 0; i < recs.count("/result/result/records"); ++i) {
        const std::string p = "/result/result/records/" + std::to_string(i);
        if (recs.str(p + "/song") != "main-01" || recs.str(p + "/seed") != "20261203" ||
            recs.str(p + "/engine_mode") != "default" || recs.str(p + "/set") != "original")
            continue;
        const std::size_t n = recs.count(p + "/record/boundaries");
        density = n == 4;
        for (std::size_t b = 0; b < n; ++b) {
            const std::string q = p + "/record/boundaries/" + std::to_string(b);
            density = density && close(recs.num(q + "/density_step_signed"), 0.25) && close(recs.num(q + "/density_step_abs"), 0.25);
        }
    }
    r.check(density, "E17-041", "signed density a - b = 0.25 notes per beat at every boundary: " + recs.brief());
}

void outcomeBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "wrong-density");
    bool flagged = false;
    for (const auto& p : res.strings("/result/result/density_problems")) flagged = flagged || contains(p, "0.9");
    r.check(flagged, "E17-050", "density cross-check flags a report/SMF mismatch");
    res = runCase(a, "contrary");
    r.check(rr(res, "outcome") == "contrary" && close(rn(res, "primary/estimate"), -0.25), "E17-051", "contrary");
    res = runCase(a, "null");
    r.check(rr(res, "outcome") == "null" && close(rn(res, "primary/p_raw"), 1.0), "E17-052", "null when nothing changes");
    res = runCase(a, "definability");
    r.check(rr(res, "definability/moved") == "true" && rr(res, "outcome") == "null" && rr(res, "reason") == "definability_confound",
            "E17-053", "B1 definability confound -> null: " + rr(res, "outcome") + " " + rr(res, "reason"));
    res = runCase(a, "m4a");
    r.check(rr(res, "outcome") == "not_estimable" && rr(res, "reason") == "m4a_assertion_missing" &&
                res.count("/result/result/coverage") > 0,
            "E17-054", "M4a: humanize not asserted off -> not_estimable");
    res = runCase(a, "other-seed");
    r.check(rr(res, "reason") == "m4a_assertion_missing", "E17-055", "a snapshot realisation of another seed -> not_estimable");
    res = runCase(a, "notes-mismatch");
    r.check(rr(res, "outcome") == "not_estimable" && rr(res, "reason") == "notes_sha256_mismatch", "E17-056",
            "analysed notes differ from the snapshot's realised notes -> not_estimable: " + rr(res, "reason"));
    res = runCase(a, "void");
    r.check(r7e::join(res.strings("/result/result/voids")) == "main-09" && res.integer("/result/result/primary/n_units") == 23,
            "E17-057", "note identity mismatch voids the song");
    res = runCase(a, "crash-seed");
    bool timeoutListed = false;
    for (const auto& row : r7e::Entry::listing(res.run))
        timeoutListed = timeoutListed || r7e::text(row.find("exit")) == "timeout";
    r.check(res.integer("/result/result/primary/n_units") == 24 && timeoutListed &&
                res.count("/result/result/excluded_technical") == 0,
            "E17-058", "a failed seed is excluded and the song valued over the paired seeds");
    res = runCase(a, "crash-song");
    r.check(r7e::join(res.strings("/result/result/excluded_technical")) == "main-12" &&
                res.integer("/result/result/primary/n_units") == 23,
            "E17-059", "a song with no paired seed");
    // C13 raw table (EP.raw_table_checks) on the void case with the failed song: written and listed, valid schema, the
    // failed unit kept as a technical_failure row.
    res = runCase(a, "void-crash-song");
    const auto raw = res.file("raw.json");
    bool failedRow = false;
    if (raw)
        if (const auto* rows = raw->find("rows"))
            for (const auto& x : rows->items)
                failedRow = failedRow || (r7e::text(x.find("unit")) == "main-12" && r7e::text(x.find("status")) == "technical_failure");
    r.check(raw && r7e::text(raw->find("schema")) == "mg.multiverse.raw/1" && failedRow &&
                res.has("/result/written/raw.json"),
            "E17-060", "C13 raw.json written with the failed unit main-12 kept as a technical_failure row");
}

void mg766Block(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "mg766-counts");
    r.check(r7e::join(res.strings("/result/result/mg766_changed")) == "main-06" &&
                contains(rr(res, "by_construction/seam.density_step"), "main-06"),
            "E17-070", "MG-766 change listed and density step by_construction");
    res = runCase(a, "mg766-mode");
    r.check(r7e::join(res.strings("/result/result/mg766_changed")) == "main-08" &&
                contains(rr(res, "adapter/mg766_off"), "boundary-melody"),
            "E17-071", "SMF bytes differ from the transition-off mode: " + rr(res, "adapter/mg766_off"));
    // C14: no transition-off mode and no transition_counts -> mg766_differs null (never false) with its reason.
    const r7e::Entry e = r7e::rootedEntry(a, "E17", "no-counts");
    res = e.run("no-counts", "no-counts");
    const Envelope recs = e.evidence({"entry", "step", "--entry", "E17", "--step", "records", "--run", res.run.string(),
                                      "--mode", "dry"});
    bool c14 = false;
    for (std::size_t i = 0; i < recs.count("/result/result/records"); ++i) {
        const std::string p = "/result/result/records/" + std::to_string(i);
        if (recs.str(p + "/song") == "main-02" && recs.str(p + "/seed") == "20261203" &&
            recs.str(p + "/engine_mode") == "boundary-aware" && recs.str(p + "/set") == "original")
            c14 = recs.isNull(p + "/record/mg766_differs") &&
                  recs.str(p + "/record/mg766_reason") == "no transition-off mode and no transition_counts on this build";
    }
    r.check(c14, "E17-072", "planted envelope without transition_counts -> mg766_differs None with its reason");
    const std::string ck = "mg766_check/";
    r.check(rr(res, ck + "mechanical") == "not available" && res.count("/result/result/mg766_check/reasons") == 1 &&
                res.count("/result/result/mg766_check/songs_unchecked") == 24 && res.count("/result/result/mg766_changed") == 0,
            "E17-073", "mechanical MG-766 check reported not available, nothing listed as changed");
    r.check(rr(res, ck + "plan_scan/status") == "scanned" &&
                r7e::join(res.strings("/result/result/mg766_check/plan_scan/engines")) ==
                    "riser_build,tr_dropout,tr_drum_fill,tr_energy_ramp,tr_motif_pickup,tr_pivot_bridge,tr_register_sweep,"
                    "tr_rhythmic_thinning" &&
                res.integer("/result/result/mg766_check/plan_scan/count") == 0 &&
                res.integer("/result/result/mg766_check/plan_scan/of") == 24,
            "E17-074", "plan scan reads the 8 transition engines from the catalog and finds 0 of 24");
    const std::string att = rr(res, "attribution");
    r.check(contains(att, "plan scan") && contains(att, "mechanical MG-766 check was not available") && contains(att, "0 of 24") &&
                res.count("/result/result/mg766_check/attribution_by_song") == 0,
            "E17-075", "attribution rests on the plan scan: " + att);
    r.check(rr(res, "outcome") == "support", "E17-076", "the unavailable MG-766 check never changes the primary");
    // Chore C21: string-aware comment strip in the plan scan (planted plans: // and /* inside a quoted string are text;
    // a real comment still hides its engine; tr_lift is not a transition engine of the catalog).
    {
        const fs::path root = e.args().src;
        mgh::writeBytes(root / "tests/fixtures/r6/main/songs/main-05.mgl", "MGL 1\nTITLE \"a//b\"; TRACK T { ENGINE tr_dropout }\n");
        mgh::writeBytes(root / "tests/fixtures/r6/main/songs/main-06.mgl",
                        "MGL 1\nTITLE \"x/*y\"; TRACK T { ENGINE tr_lift } // ENGINE riser_build\n");
        const Envelope strip = e.analyzeCase("no-counts", e.build("no-counts", "strip"));
        r.check(strip.integer("/result/result/mg766_check/plan_scan/count") == 1 &&
                    r7e::join(strip.strings("/result/result/mg766_check/plan_scan/songs_with_hits/main-05")) == "tr_dropout",
                "E17-077", "chore C21: // and /* inside a quoted string are text; a real comment still hides its engine: " +
                               strip.brief());
    }
    res = runCase(a, "plan-hits");
    r.check(res.integer("/result/result/mg766_check/plan_scan/count") == 1 &&
                res.count("/result/result/mg766_check/plan_scan/songs_with_hits") == 1 &&
                r7e::join(res.strings("/result/result/mg766_check/plan_scan/songs_with_hits/main-03")) == "tr_dropout" &&
                res.count("/result/result/mg766_check/attribution_by_song") == 1 &&
                rr(res, "mg766_check/attribution_by_song/main-03") == "unverified" && contains(rr(res, "attribution"), "1 of 24") &&
                contains(rr(res, "by_construction/seam.density_step"), "unverified"),
            "E17-078", "a plan naming a transition engine is unverified; commented engines are not hits");
    res = runCase(a, "no-strategy-catalog");
    r.check(rr(res, "mg766_check/plan_scan/status") == "catalog_missing" && contains(rr(res, "attribution"), "could not run") &&
                res.count("/result/result/mg766_check/attribution_by_song") == 24,
            "E17-079", "no catalog: every unchecked song unverified");
    res = runCase(a, "empty-counts");
    r.check(rr(res, "mg766_check/mechanical") == "not available" && res.count("/result/result/mg766_check/songs_unchecked") == 24,
            "E17-080", "chore C21: transition_counts {} treated as absent");
}

void sepBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "sep1-missing");
    r.check(rr(res, "outcome") == "not_estimable" && rr(res, "reason") == "sep1_missing" &&
                res.integer("/result/result/strata/polyphonic/songs") == 1 &&
                res.integer("/result/result/strata/monophonic/songs") == 23 && pKeysAt(res, "/result/result/strata").empty(),
            "E17-090", "sep/1 missing -> not_estimable with strata: " + rr(res, "reason"));
    res = runCase(a, "sep1-scope");
    r.check(rr(res, "outcome") == "support" && r7e::join(res.strings("/result/result/out_of_scope")) == "main-14" &&
                res.integer("/result/result/primary/n_units") == 23,
            "E17-091", "with sep/1 reported, a song still out of scope is excluded and listed");
    res = runCase(a, "sep1-real-key");
    r.check(rr(res, "outcome") == "support" && r7e::join(res.strings("/result/result/out_of_scope")) == "main-14", "E17-092",
            "chore C21: sep/1 read from cadence_voice_separation, as studio prints it");
    res = runCase(a, "sep1-old-key");
    r.check(rr(res, "outcome") == "support" && r7e::join(res.strings("/result/result/out_of_scope")) == "main-14", "E17-094",
            "chore C29: an explicit sep/1 under voice_separation alone still classes");
    res = runCase(a, "void-and-poly");
    std::set<std::string> units;
    if (const auto raw = res.file("raw.json"))
        if (const auto* rows = raw->find("rows"))
            for (const auto& x : rows->items) units.insert(r7e::text(x.find("unit")));
    r.check(r7e::join(res.strings("/result/result/voids")) == "main-09" &&
                r7e::join(res.strings("/result/result/out_of_scope")) == "main-14" && units.size() == 22 &&
                !units.count("main-09") && !units.count("main-14"),
            "E17-095", "chore C20: raw.json leaves out the void and the out-of-scope song");

    // Chore C29 item 5: a seam report with neither sep key fails the run, naming the key and the unit's file (the old
    // KeyError; the step list's `entry step --step scored` and the analysis both read it). Planted on sep1-real-key: the
    // main-03 unhumanised analyze replies lose cadence_voice_separation.
    const r7e::Entry e = r7e::rootedEntry(a, "E17", "sep1-real-key");
    const fs::path run = e.build("sep1-real-key", "no-sep");
    std::string file;
    for (const auto& row : r7e::Entry::listing(run)) {
        const auto* argv = row.find("argv");
        if (!argv) continue;
        std::string words;
        for (const auto& x : argv->items) words += x.text + " ";
        if (!contains(words, " analyze ") || !contains(words, "main-03.mgl") || !contains(words, "--humanize off")) continue;
        const int call = std::atoi(r7e::text(row.find("call")).c_str());
        auto doc = r7e::parse(r7e::Entry::callBytes(run, call));
        if (r7e::erase(doc, "/result/seams/cadence_voice_separation")) {
            r7e::Entry::setCall(run, call, r7e::dump(doc));
            if (file.empty()) file = r7e::text(row.find("path"));
        }
    }
    res = e.analyzeCase("sep1-real-key", run);
    r.check(!file.empty() && res.exit == 5 && res.errorCode() == "entry.validation.missing_key" &&
                contains(res.errorMessage(), "voice_separation") && contains(res.errorMessage(), "call-"),
            "E17-093", "chore C29: the missing sep keys end the run, the key and the file named: " + res.brief());
}

void refusalBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "route");
    r.check(rr(res, "outcome") == "not_estimable" && rr(res, "reason") == "studio_route_missing" &&
                r7e::Entry::listing(res.run).size() == 1,
            "E17-100", "route missing -> refused after the catalog only");
    res = runCase(a, "seeds");
    r.check(rr(res, "reason") == "seeds_differ" && r7e::Entry::listing(res.run).empty(), "E17-101",
            "other seeds refused before any call");
}

void exploratoryBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "explo-refused");
    r.check(rr(res, "exploratory/status") == "refused", "E17-110", "set hash differs from the registered value -> refused");
    res = runCase(a, "exploratory");
    const std::string x = "exploratory/";
    r.check(rr(res, x + "status") == "run" && r7e::join(res.strings("/result/result/exploratory/excluded_fallback")) == "main-10",
            "E17-111", "exploratory runs: " + rr(res, x + "detail"));
    r.check(close(rn(res, x + "rows/seam.harmonic_continuity/estimate"), 0.1) &&
                close(rn(res, x + "rows/seam.pitch_jump (semitones)/estimate"), 0.0) &&
                res.integer("/result/result/exploratory/rows/seam.harmonic_continuity/n_units") == 23,
            "E17-112", "DiD hand values");
    r.check(res.integer("/result/result/exploratory/manipulation_check/transition_rule_counts/transition.tr_lift") == 24 * 5 * 3,
            "E17-113", "manipulation check counts");
    r.check(pKeysAt(res, "/result/result/exploratory").empty() && contains(rr(res, x + "label"), "claim-free"), "E17-114",
            "exploratory block has no p and is claim-free");
    r.check(rr(res, "outcome") == "support", "E17-115", "the exploratory block never changes the primary");
    res = runCase(a, "explo-no-counts");
    const std::string mc = "exploratory/manipulation_check/";
    r.check(contains(rr(res, mc + "method"), "TRANSITION-track") &&
                r7e::join(res.strings("/result/result/exploratory/manipulation_check/inactive")) == "main-07" &&
                rr(res, mc + "by_song/main-07") == "transition engine inactive" &&
                rr(res, mc + "by_song/main-01") == "transition engine active" &&
                res.count("/result/result/exploratory/manipulation_check/by_song") == 24,
            "E17-116", "no transition_counts: TRANSITION-track notes compared, identical notes -> inactive");
    res = runCase(a, "explo-tampered");
    r.check(rr(res, x + "status") == "refused" && contains(rr(res, x + "detail"), "main-05"), "E17-117",
            "a plan off its manifest line refuses the exploratory block");
}

// Chore C21 (research condition 9): every seams key E17 reads is in the fixture captured from real studio output.
void realSeamsBlock(mgh::Report& r, const r7e::Args& a) {
    mgh::JsonValue seams;
    try {
        seams = r7e::parse(mgh::readBytes(a.src / "tests/r6/e17/fixtures/seams-01_ignition.json"));
    } catch (const std::exception&) {
    }
    bool keys = true;
    for (const char* k : {"cadence_voice_separation", "cadence_scope", "cadence_scope_flags", "boundaries", "scored_notes"})
        keys = keys && seams.find(k);
    r.check(keys, "E17-120", "condition 9: real `studio analyze --all` seams carry every key E17 reads");
    r.check(r7e::text(seams.find("cadence_voice_separation")) == "sep/1" && !seams.find("voice_separation"), "E17-121",
            "condition 9: real seams report sep/1 under cadence_voice_separation");
    const auto* sn = seams.find("scored_notes");
    const auto* tracks = sn ? sn->find("tracks") : nullptr;
    r.check(sn && sn->find("notes_sha256") && tracks && !tracks->items.empty() && tracks->items[0].find("name") &&
                tracks->items[0].find("identity_sha256") && tracks->items[0].find("notes_sha256"),
            "E17-122", "condition 9: real scored_notes carry notes_sha256 and per-track name, identity_sha256, notes_sha256");
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E17", "base");
    e.o10(r, "base", "E17-O10");
    e.missingKey(r, "base", 3, "{\"ok\": true, \"result\": {}}", "E17-K01");
    Envelope res = e.analyze(e.build("base", "raise"), {"--mode", "dry"}, std::string("{\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E17-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("base", "registered"), {"--mode", "registered"}, std::string("{\"VARIANT_SET_SHA256\":\"00\"}"));
    r.check(res.exit == 7, "E17-R02", "test overrides are refused in registered mode: " + res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e17, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e17");
    mgh::Report r("r6_e17");
    if (!r.check(a.error.empty(), "E17-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E17");
    e.verifyFixtures(r, "E17-F");
    r7e::verifyRoots(r, a, "E17-F");
    settingsBlock(r, e);
    baseBlock(r, a);
    outcomeBlock(r, a);
    mg766Block(r, a);
    sepBlock(r, a);
    refusalBlock(r, a);
    exploratoryBlock(r, a);
    realSeamsBlock(r, a);
    conditionBlocks(r, a);
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(a.src / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        r.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E17-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        r.check(false, "E17-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return r.finish();
}
