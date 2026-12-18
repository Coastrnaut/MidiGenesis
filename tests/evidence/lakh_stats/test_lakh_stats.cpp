// MG-3705: evidence.lakh_stats_rules, _determinism, _no_per_song and _refusals. Generates synthetic inputs in code
// (a Lakh and a GigaMIDI source: made-up md5s, sha256s, track ids TRSYN..., artist keys artist-zq-N, metric values) and
// never reads the Lakh or GigaMIDI dataset or any file in MidiGenesis-tmp. The rules file is planted, so the success cases call the library with the planted pin; the
// command's own rules check is proved by the refusal case.
// Usage: mg_evidence_lakh_stats_test CASE
#include "canonjson.h"
#include "cli.h"
#include "files.h"
#include "lakh_stats.h"

#include "../../support/mg_temp_dir.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

using namespace mgevidence;
using mg::Json;

namespace {

int failures = 0;

void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

std::string md5(int n) {
    std::string s = std::to_string(n);
    return "a" + std::string(31 - s.size(), '0') + s;
}
std::string track(int n) {
    char b[32];
    std::snprintf(b, sizeof b, "TRSYN%013d", n);
    return b;
}
std::string artist(int a) { return "artist-zq-" + std::to_string(a); }
std::string pathOf(int n) { return "C:/synthetic-lakh/" + md5(n) + ".mid"; }
std::string shaOf(int n) { return "5ha" + md5(n); }

double r6(double x) {
    const double y = std::round(x * 1e6) / 1e6;
    return y == 0.0 ? 0.0 : y;
}
bool near(const Json& j, double want) { return j.isNumber() && std::fabs(j.asDouble() - r6(want)) < 1e-9; }

struct Row {
    int n = 0;
    int artist = 0;
    int fold = 0;
    std::string t1, t2;
    bool minority = false;
    bool ok = true;
    double a = 0, b = 0, lead = NAN;
    std::string gTier;  // non-empty: a GigaMIDI row (genre in t1, tier G1/G2/G3)
    std::string keyPrefix;
    bool industrial = false;
};

struct World {
    std::vector<Row> rows;
    int next = 0;
    std::vector<std::string> extraCd2c;  // label lines for tracks outside the corpus
    std::string tags;                    // Last.fm export
    std::string scorer = "5c0e5c0e";
    int e2Artist = 0;

    Row& giga(int artistId, int fold, const std::string& genre, const std::string& tier) {
        Row& r = add(artistId, fold, genre);
        r.gTier = tier;
        return r;
    }

    Row& add(int artistId, int fold, const std::string& t1, const std::string& t2 = {}) {
        Row r;
        r.n = next++;
        r.artist = artistId;
        r.fold = fold;
        r.t1 = t1;
        r.t2 = t2;
        rows.push_back(r);
        return rows.back();
    }
};

// The planted world of the rules case (see the header comment of each genre).
World buildWorld() {
    World w;
    int nextArtist = 1000;
    // Rock: 200 T1 files, one artist each, fold = artist % 5; m.a = i, m.b = i % 4, m.c unknown; plus 5 failed rows.
    for (int i = 0; i < 200; ++i) {
        const int a = nextArtist++;
        Row& r = w.add(a, a % 5, "Rock");
        r.a = i;
        r.b = i % 4;
        r.lead = 60 + i % 12;
    }
    for (int i = 0; i < 5; ++i) {
        const int a = nextArtist++;
        w.add(a, a % 5, "Rock").ok = false;
    }
    // Beta: 150 T1 + 60 T2 (5 with a minority label): profile at T1+T2, T1-only beside it.
    for (int i = 0; i < 210; ++i) {
        const int a = nextArtist++;
        Row& r = i < 150 ? w.add(a, a % 5, "Beta") : w.add(a, a % 5, "", "Beta");
        r.minority = i >= 150 && i < 155;
        r.a = i;
        r.b = 210 - i;
    }
    // Gamma: 99 T1 -> count_only. Delta: 100 T1 -> descriptive.
    for (int i = 0; i < 99; ++i) {
        w.add(nextArtist, nextArtist % 5, "Gamma");
        ++nextArtist;
    }
    for (int i = 0; i < 100; ++i) {
        Row& r = w.add(nextArtist, nextArtist % 5, "Delta");
        ++nextArtist;
        r.a = i * 0.5;
    }
    // Epsilon: 120 T1 files over 40 artists (3 each) and 79 unlabelled files of the same artists -> T3; 199 in all,
    // descriptive at T1.
    const int epsBase = nextArtist;
    nextArtist += 40;
    for (int i = 0; i < 120; ++i) w.add(epsBase + i / 3, (epsBase + i / 3) % 5, "Epsilon").a = i;
    for (int i = 0; i < 79; ++i) w.add(epsBase + i % 40, (epsBase + i % 40) % 5, "").a = i;
    // Iota: 150 single-file artists in fold 0 and 50 in folds 1-4: rotation 0 fits on 50 files.
    for (int i = 0; i < 150; ++i) w.add(nextArtist++, 0, "Iota").a = i;
    for (int i = 0; i < 50; ++i) {
        const int a = nextArtist++;
        w.add(a, 1 + a % 4, "Iota").a = 150 + i;
    }
    // T3 thresholds: E2 has 2 labelled tracks (no T3), E70 has 7 Eta + 3 Theta (70%: T3 Eta), E69 9 Eta + 4 Theta.
    const int e2 = nextArtist++, e70 = nextArtist++, e69 = nextArtist++;
    w.e2Artist = e2;
    w.extraCd2c.push_back(track(888888) + "\tEta");  // an MSD track of E2 outside the corpus (artist_keys case)
    for (int i = 0; i < 2; ++i) w.add(e2, e2 % 5, "Eta");
    w.add(e2, e2 % 5, "");
    for (int i = 0; i < 7; ++i) w.add(e70, e70 % 5, "Eta");
    for (int i = 0; i < 3; ++i) w.add(e70, e70 % 5, "Theta");
    w.add(e70, e70 % 5, "");
    for (int i = 0; i < 9; ++i) w.add(e69, e69 % 5, "Eta");
    for (int i = 0; i < 4; ++i) w.add(e69, e69 % 5, "Theta");
    w.add(e69, e69 % 5, "");
    // 30 unlabelled single-file artists.
    for (int i = 0; i < 30; ++i) {
        w.add(nextArtist, nextArtist % 5, "");
        ++nextArtist;
    }
    // Kappa: 150 Lakh T1 + 50 Giga G2 = 200 at level A (profile A); one Giga file shares the first Kappa Lakh artist's
    // key (one cluster across sources), one has the variant key "the <key>" of the second.
    const int kapBase = nextArtist;
    for (int i = 0; i < 150; ++i) {
        const int a = nextArtist++;
        w.add(a, a % 5, "Kappa").a = i;
    }
    for (int i = 0; i < 50; ++i) {
        const int a = i == 0 ? kapBase : (i == 1 ? kapBase + 1 : nextArtist++);
        Row& r = w.giga(a, a % 5, "Kappa", "G2");
        r.a = 150 + i;
        if (i == 1) r.keyPrefix = "the ";
    }
    // Lambda: 150 Lakh T1 + 30 Lakh T2 + 20 Giga G3: A 150, B 180, C 200 (profile C, level A beside it).
    for (int i = 0; i < 200; ++i) {
        const int a = nextArtist++;
        if (i < 150) w.add(a, a % 5, "Lambda").a = i;
        else if (i < 180) w.add(a, a % 5, "", "Lambda").a = i;
        else w.giga(a, a % 5, "Lambda", "G3").a = i;
    }
    // Industrial reference: Lambda files 0..29 (Lakh, 30 artists) and its 20 Giga files, plus the 5 failed Rock rows
    // (not scored, so not members): n 50.
    for (Row& r : w.rows) {
        if (r.t1 == "Lambda" && (r.a < 30 || !r.gTier.empty())) r.industrial = true;
        if (r.t1 == "Rock" && !r.ok) r.industrial = true;
    }
    // Amendment 19 (top 3 artist groups over one third of the files: descriptive only), both at level A, n 210.
    // Mu: exactly one third (3 groups of 24, 23 and 23 files = 70) stays a profile; 168 Lakh and 42 Giga G2 files, so
    // Lakh holds exactly 4/5 (single-source dominated: Lakh). Nu: 24 + 24 + 23 = 71 files, just over one third, becomes
    // descriptive; all 210 are Giga G1 (single-source dominated: GigaMIDI).
    for (int k = 0; k < 3; ++k) {
        const int a = nextArtist++;
        for (int i = 0; i < (k == 0 ? 24 : 23); ++i) w.add(a, a % 5, "Mu").a = i;
    }
    for (int i = 0; i < 98; ++i) {
        const int a = nextArtist++;
        w.add(a, a % 5, "Mu").a = i;
    }
    for (int i = 0; i < 42; ++i) {
        const int a = nextArtist++;
        w.giga(a, a % 5, "Mu", "G2").a = i;
    }
    for (int k = 0; k < 3; ++k) {
        const int a = nextArtist++;
        for (int i = 0; i < (k == 2 ? 23 : 24); ++i) w.giga(a, a % 5, "Nu", "G1").a = i;
    }
    w.extraCd2c.push_back(track(999998) + "\tNu");  // the CD2C genre list holds Nu (genres come from CD2C)
    for (int i = 0; i < 139; ++i) {
        const int a = nextArtist++;
        w.giga(a, a % 5, "Nu", "G1").a = i;
    }
    // Zeta: a CD2C label held only by a track outside the corpus.
    w.extraCd2c.push_back(track(999999) + "\tZeta");
    // Last.fm tags on the first Rock tracks (rows 0..8).
    auto tag = [&](int n, const std::string& t, int v) { w.tags += track(n) + "\t" + t + "\t" + std::to_string(v) + "\n"; };
    tag(0, "funk", 100), tag(0, "rock", 80), tag(0, "pop", 60);                       // funk
    tag(1, "funk", 100), tag(1, "industrial", 90), tag(1, "x", 10);                   // both: conflict
    tag(2, "a", 100), tag(2, "b", 90), tag(2, "c", 80), tag(2, "funk", 70);           // 4th: none
    tag(3, "a", 100), tag(3, "funk", 50), tag(3, "b", 50), tag(3, "c", 50);           // 3 tied at 2nd-4th: none counts
    tag(4, "x", 100), tag(4, "funk", 49), tag(4, "y", 10);                            // 49 < 50: none
    tag(5, "x", 100), tag(5, "funk", 50), tag(5, "y", 10);                            // 50: funk
    tag(6, "funk", 100), tag(6, "x", 50);                                             // 2 tags: none
    tag(7, "Industrial Metal", 100), tag(7, "a", 20), tag(7, "b", 10);                // industrial
    tag(8, "P-Funk", 100), tag(8, "a", 1), tag(8, "b", 1);                            // funk
    tag(9, "x", 100), tag(9, "a", 60), tag(9, "b", 60), tag(9, "c", 60), tag(9, "industrial", 60);  // four tied for 3rd: none
    tag(10, "x", 100), tag(10, "funk", 80), tag(10, "y", 80), tag(10, "z", 10);    // two tied for 2nd: both count (funk)
    tag(777777, "funk", 100), tag(777777, "a", 1), tag(777777, "b", 1);               // not in the corpus
    return w;
}

std::string num(double v) {
    if (std::isnan(v)) return "";
    char b[64];
    std::snprintf(b, sizeof b, "%.17g", v);
    return b;
}

// giga-select's combined corpus (MG-3709, amendment 12): Lakh and GigaMIDI rows, a source column, final folds, the
// file sha256 and the artist group (a "the <key>" variant is in the group of <key>). Header as a "# " comment line.
std::string corpusText(const World& w, bool reverse = false, bool withArtist = true) {
    std::string s = std::string("# path\tmd5\ttrack\tscore\tfold\t") + (withArtist ? "artist_key\t" : "") +
                    "lead_track\tlead_median_pitch\tlead_name\tsource\tgenre\ttier\tfile_sha256\tartist_group\tindustrial_tag\n";
    std::vector<Row> rows = w.rows;
    if (reverse) std::reverse(rows.begin(), rows.end());
    for (const Row& r : rows) {
        const bool giga = !r.gTier.empty();
        s += pathOf(r.n) + "\t" + md5(r.n) + "\t" + (giga ? std::string() : track(r.n)) + "\t0.9\t" + std::to_string(r.fold) +
             "\t" + (withArtist ? r.keyPrefix + artist(r.artist) + "\t" : "") + "1:2\t" + num(r.lead) + "\tLead\t" +
             (giga ? "giga\t" + r.t1 + "\t" + r.gTier : std::string("lakh\t\t")) + "\t" + shaOf(r.n) + "\t" + artist(r.artist) + "\t" + (r.industrial ? "1" : "0") + "\n";
    }
    return s;
}

const char* kTableHeader = "file\tsha256\tscorer_sha256\tlead_track\trow_status\tm.a\tm.b\tm.c\tstatus:m.a\tstatus:m.b\tstatus:m.c\n";

// The source's MG-3703 score table. The giga table is a superset: it also holds unselected candidates whose cells are
// not numbers, which must never be read.
std::string tableText(const World& w, bool reverse = false, bool giga = false) {
    std::string s = kTableHeader;
    std::vector<Row> rows = w.rows;
    if (reverse) std::reverse(rows.begin(), rows.end());
    for (const Row& r : rows) {
        if (r.gTier.empty() == giga) continue;
        if (r.ok) s += pathOf(r.n) + "\t" + shaOf(r.n) + "\t" + w.scorer + "\tLead\tok\t" + num(r.a) + "\t" + num(r.b) + "\t\tknown\tknown\tno lead\n";
        else s += pathOf(r.n) + "\t" + shaOf(r.n) + "\t" + w.scorer + "\t\terror: parse\t\t\t\tnot scored\tnot scored\tnot scored\n";
    }
    if (giga)
        for (int i = 0; i < 20; ++i)
            s += "C:/synthetic-lakh/cand/" + md5(600000 + i) + ".mid\t" + shaOf(600000 + i) + "\tother-scorer\tLead\tok\tnot-a-number\tx\t\tknown\tknown\tno lead\n";
    return s;
}

std::string cd2cText(const World& w) {
    std::string s = "# synthetic CD2C\n";
    for (const Row& r : w.rows)
        if (!r.t1.empty() && r.gTier.empty()) s += track(r.n) + "\t" + r.t1 + "\n";
    for (const auto& l : w.extraCd2c) s += l + "\n";
    return s;
}

std::string cd2Text(const World& w) {
    std::string s = "# synthetic CD2\n";
    for (const Row& r : w.rows)
        if (!r.t2.empty()) s += track(r.n) + "\t" + r.t2 + (r.minority ? "\tRock" : "") + "\n";
    return s;
}

const char* kSelection = "{\"schema\": \"mg.lakh.selection.v1\", \"removed\": {\"validity\": 3}, \"stage1_rows\": 1}\n";
const char* kGigaSelection = "{\"schema\": \"mg.giga.selection.v1\", \"kept\": 70, \"removed\": {\"parse\": 2}}\n";
const char* kRules = "# planted rules\nsection 1 text\n\n## 32. Amendment 19\nconcentration\n\n## 33. Later amendment\nlater text\n";

lakhstats::Inputs inputsOf(const World& w, bool reverse = false, int jobs = 1) {
    lakhstats::Inputs in;
    in.rules = kRules;
    // giga first: the document lists the sources by name, whatever the input order
    in.corpus = corpusText(w, reverse);
    in.sources.push_back({kGigaSelection, tableText(w, reverse, true)});
    in.sources.push_back({kSelection, tableText(w, reverse)});
    in.cd2c = cd2cText(w);
    in.cd2 = cd2Text(w);
    in.lastfm = w.tags;
    in.computedUtc = "2026-12-18T20:00:00Z";
    in.leadRule = "mg3706-highest-median-30pct-v1";
    in.jobs = jobs;
    return in;
}

std::string plantedPin() { return sha256(lakhstats::rulesFrozenPart(kRules)); }

void rulesCase() {
    check(lakhstats::rulesFrozenPart(kRules) == "# planted rules\nsection 1 text\n\n## 32. Amendment 19\nconcentration\n",
          "pinned part ends before the blank line of section 33");
    check(lakhstats::rulesFrozenPart("abc\n") == "abc\n", "no later amendment: whole file");
    const World w = buildWorld();
    const Json doc = lakhstats::computeStatistics(inputsOf(w), plantedPin());
    const Json& g = doc["genres"];

    // Rock: profile at T1
    const Json& rock = g["Rock"];
    check(rock["status"].asString() == "profile" && rock["tier"].asString() == "A" && rock["eligible"].asBool() &&
              !rock["thin"].asBool() && rock["expected_tier"].asString() == "A",
          "Rock is a level A profile, not thin");
    check(rock["n"].asInt() == 200, "Rock n excludes the 5 failed rows");
    const Json& ma = rock["stats"]["m.a"];
    check(near(ma["p5"], 0.05 * 199) && near(ma["p25"], 0.25 * 199) && near(ma["p50"], 99.5) && near(ma["p95"], 0.95 * 199),
          "type 7 quantiles of 0..199");
    check(near(ma["unknown_share"], 0.0) && ma["n_known"].asInt() == 200, "m.a counts");
    check(ma["p5_ci"].isArray() && ma["p5_ci"].asArray().size() == 2 &&
              ma["p5_ci"].asArray()[0].asDouble() <= ma["p5_ci"].asArray()[1].asDouble(),
          "p5 CI is [low, high]");
    check(ma["lead_rule"].asString() == "mg3706-highest-median-30pct-v1", "lead_rule copied");
    check(near(rock["stats"]["m.b"]["mode_share"], 0.25), "mode share of i % 4");
    const Json& mc = rock["stats"]["m.c"];
    check(mc["n_known"].asInt() == 0 && mc["n_unknown"].asInt() == 200 && mc["p5"].isNull() && mc["p5_ci"].isNull() &&
              near(mc["unknown_share"], 1.0),
          "an all-unknown metric has null quantiles");
    check(rock["quantile_rule"].asString() == "hyndman_fan_7" && rock["computed_utc"].asString() == "2026-12-18T20:00:00Z",
          "quantile rule and computed time");
    check(rock["rotations"].asArray().size() == 5, "five rotations");
    // rotation 0 by hand: fit = folds 1-4, held = fold 0
    std::vector<double> fitA, fitB, fitLead, heldA;
    for (const Row& r : w.rows)
        if (r.t1 == "Rock" && r.ok) {
            if (r.fold == 0) heldA.push_back(r.a);
            else {
                fitA.push_back(r.a);
                fitB.push_back(r.b);
                fitLead.push_back(r.lead);
            }
        }
    const Json& rot0 = rock["rotations"].asArray()[0];
    check(rot0["rotation"].asInt() == 0 && rot0["held_out_fold"].asInt() == 0 && rot0["n_fit"].asInt() == static_cast<std::int64_t>(fitA.size()) &&
              rot0["heldout_n"].asInt() == static_cast<std::int64_t>(heldA.size()) && !rot0["fit_too_small"].asBool(),
          "rotation 0 counts");
    check(rot0["fit_folds"].asArray().size() == 4 && rot0["fit_folds"].asArray()[0].asInt() == 1, "rotation 0 fits on folds 1-4");
    const double p5 = mg::xstats::quantile7(fitA, 0.05), p95 = mg::xstats::quantile7(fitA, 0.95);
    std::int64_t below = 0, above = 0;
    for (double v : heldA) {
        if (v < p5) ++below;
        if (v > p95) ++above;
    }
    const Json& r0a = rot0["stats"]["m.a"];
    check(near(r0a["p5"], p5) && r0a["heldout_known"].asInt() == static_cast<std::int64_t>(heldA.size()) &&
              r0a["heldout_below_p5"].asInt() == below && r0a["heldout_above_p95"].asInt() == above,
          "rotation 0 fit quantiles and held-out counts");
    check(near(rock["spearman"]["m.a|m.b"], mg::xstats::spearman(fitA, fitB)), "Spearman over rotation 0 fit files");
    check(rock["spearman"]["m.a|m.c"].isNull() && rock["spearman"].asObject().size() == 3, "Spearman pairs, unknown pair null");
    check(near(rock["lead_median_pitch_p50"], mg::xstats::quantile7(fitLead, 0.5)), "lead median pitch P50");

    // Beta: profile at level B with level A beside it
    const Json& beta = g["Beta"];
    check(beta["status"].asString() == "profile" && beta["tier"].asString() == "B" && beta["n"].asInt() == 210,
          "Beta is a level B profile");
    check(beta["level_a_only"]["n"].asInt() == 150 && beta["level_a_only"]["stats"].isObject(), "Beta level A beside it");
    // Kappa: Lakh T1 + Giga G2 reach 200 at level A; one artist key shared across sources is one cluster
    const Json& kappa = g["Kappa"];
    check(kappa["status"].asString() == "profile" && kappa["tier"].asString() == "A" && kappa["n"].asInt() == 200 &&
              kappa["n_by_source"]["giga"].asInt() == 50 && kappa["n_by_source"]["lakh"].asInt() == 150,
          "Kappa: Giga G2 counts at level A");
    check(kappa["n_artists"].asInt() == 198 && kappa["n_by_tier"]["G2"].asInt() == 50,
          "a key shared across sources and a variant group are one artist each");
    {
        // rotation 0 per-source block: both sources present, n_known sums to the pooled fit n_known
        const Json& k0 = kappa["rotations"].asArray()[0];
        const Json& bs = k0["by_source"];
        check(bs["lakh"]["stats"]["m.a"].contains("p5") && bs["giga"]["stats"]["m.a"].contains("p95"), "by_source block in rotation 0");
        check(bs["lakh"]["stats"]["m.a"]["n_known"].asInt() + bs["giga"]["stats"]["m.a"]["n_known"].asInt() ==
                  k0["stats"]["m.a"]["n_known"].asInt(),
              "per-source n_known sums to the pooled n_known");
        check(bs["lakh"]["stats"]["m.a"]["p5"].isNumber() && bs["giga"]["stats"]["m.a"]["p5"].isNull(),
              "per-source quantiles only from 100 known values");
        check(!kappa["rotations"].asArray()[1].contains("by_source"), "by_source in rotation 0 only");
    }
    check(doc["labels"]["artist_groups_multi_key"].asInt() == 1, "the variant group is reported");
    // Lambda: A 150, B 180, C 200 (Giga G3 at level C)
    const Json& lambda = g["Lambda"];
    check(lambda["status"].asString() == "profile" && lambda["tier"].asString() == "C" && lambda["n_by_level"]["A"].asInt() == 150 &&
              lambda["n_by_level"]["B"].asInt() == 180 && lambda["n_by_level"]["C"].asInt() == 200 && lambda["level_a_only"]["n"].asInt() == 150,
          "Lambda: Giga G3 counts at level C");
    check(doc["labels"]["T2_with_minority"].asInt() == 5, "CD2 minority lines counted in T2");
    // Gamma 99: count_only; Delta 100: descriptive
    const Json& gamma = g["Gamma"];
    check(gamma["status"].asString() == "count_only" && gamma["tier"].isNull() && gamma["thin"].asBool() &&
              !gamma.contains("stats") && gamma["n"].asInt() == 99,
          "99 files: count only");
    const Json& delta = g["Delta"];
    check(delta["status"].asString() == "descriptive" && delta["tier"].asString() == "A" && delta["thin"].asBool() &&
              delta["stats"].isObject() && !delta.contains("rotations") && !delta["eligible"].asBool(),
          "100 files: descriptive, no rotations");
    // Epsilon: T3 from the artist majority; descriptive on T1 (smallest set reaching 100)
    const Json& eps = g["Epsilon"];
    check(eps["n_by_level"]["A"].asInt() == 120 && eps["n_by_level"]["C"].asInt() == 199 &&
              eps["status"].asString() == "descriptive" && eps["tier"].asString() == "A",
          "199 files: descriptive on the smallest set reaching 100");
    // Iota: rotation 0 fit too small
    const Json& iota = g["Iota"];
    check(iota["status"].asString() == "profile" && iota["rotations"].asArray()[0]["fit_too_small"].asBool() &&
              !iota["rotations"].asArray()[0].contains("stats") && iota["rotations"].asArray()[1]["stats"].isObject(),
          "a fit set under 100 carries counts only");
    check(iota["spearman"].asObject().empty() && iota["lead_median_pitch_p50"].isNull(), "no Spearman or lead P50 under 100");
    // T3 thresholds: E70 qualifies (70%), E2 (2 tracks) and E69 (69%) do not
    check(g["Eta"]["n_by_level"]["A"].asInt() == 18 && g["Eta"]["n_by_level"]["C"].asInt() == 19,
          "T3 at 3 tracks and 70% only");
    // Amendment 19: exactly one third stays a profile, just over one third is descriptive whatever its n
    const Json& mu = g["Mu"];
    check(mu["status"].asString() == "profile" && mu["eligible"].asBool() && mu["n"].asInt() == 210 &&
              near(mu["top3_artist_share"], 70.0 / 210) && mu["concentration"].isNull() && mu["rotations"].isArray(),
          "top 3 groups at exactly one third: profile");
    check(mu["single_source_dominated"].isString() && mu["single_source_dominated"].asString() == "Lakh",
          "one source at exactly 4/5: single-source note");
    const Json& nu = g["Nu"];
    check(nu["status"].asString() == "descriptive" && !nu["eligible"].asBool() && nu["thin"].asBool() &&
              nu["tier"].asString() == "A" && nu["n"].asInt() == 210 && near(nu["top3_artist_share"], 71.0 / 210) &&
              nu["concentration"].isString() && !nu.contains("rotations") && !nu.contains("spearman") &&
              nu["stats"].isObject(),
          "top 3 groups just over one third: descriptive, with its concentration");
    check(nu["single_source_dominated"].isString() && nu["single_source_dominated"].asString() == "GigaMIDI",
          "Nu is single-source dominated: GigaMIDI");
    check(g["Kappa"]["single_source_dominated"].isNull() && g["Rock"]["concentration"].isNull() &&
              near(g["Rock"]["top3_artist_share"], 3.0 / 200),
          "Kappa (3/4 Lakh) has no single-source note; Rock's share is reported");
    check(g["Zeta"]["n"].asInt() == 0 && g["Zeta"]["status"].asString() == "count_only", "labels come from the CD2C file");
    const Json& bt = doc["labels"]["by_tier"];
    check(bt["T3"].asInt() == 80 && bt["unlabelled"].asInt() == 32 && bt["G2"].asInt() == 92 && bt["G3"].asInt() == 20 &&
              bt["G1"].asInt() == 210,
          "tier counts");
    // all genres, both sources
    check(doc["all"]["n"].asInt() == 1886 && doc["all"]["by_tier"]["unlabelled"].asInt() == 32 &&
              doc["all"]["by_source"]["giga"].asInt() == 322,
          "all-genre n over both sources");
    check(!doc.contains("all_lakh_full"), "no all-Lakh block (stage 2 dropped, section 21)");
    // selections copied plus score_failed, per source; inputs listed by source name
    check(doc["selection"]["lakh"]["removed"]["validity"].asInt() == 3 && doc["selection"]["lakh"]["score_failed"].asInt() == 5 &&
              doc["selection"]["giga"]["kept"].asInt() == 70 && doc["selection"]["giga"]["score_failed"].asInt() == 0,
          "selections copied, score_failed added");
    check(doc["inputs"]["sources"].asArray().size() == 2 && doc["inputs"]["sources"].asArray()[0]["source"].asString() == "lakh",
          "inputs listed lakh first");
    // Last.fm
    const Json& lf = doc["lastfm"];
    check(lf["funk"]["n"].asInt() == 4 && lf["industrial"]["n"].asInt() == 1 && lf["conflict"].asInt() == 1,
          "Last.fm sets: conflict, top 3 = at most 3 tags at or above (amendment 18: four tied for 3rd none, two tied for 2nd both), "
          "0.5 x strongest, >= 3 tags, case");
    check(!lf["funk"].contains("stats") && lf["funk"]["labels"]["Rock"].asInt() == 4, "under 100: n and labels only");
    check(lf["note"].asString().find("non-commercial") != std::string::npos, "S1264 note");
    // MSD-wide T3 labels (artist_keys.tsv): E2's third labelled track is outside the corpus, so its unlabelled file
    // becomes T3 Eta
    {
        lakhstats::Inputs in2 = inputsOf(w);
        std::string ak = "track\tartist_key\n";
        for (const Row& r : w.rows)
            if (r.gTier.empty()) ak += track(r.n) + "\t" + r.keyPrefix + artist(r.artist) + "\n";
        ak += track(888888) + "\t" + artist(w.e2Artist) + "\n";
        in2.artistKeys = ak;
        const Json d2 = lakhstats::computeStatistics(in2, plantedPin());
        check(d2["genres"]["Eta"]["n_by_level"]["C"].asInt() == 20 && d2["rules"]["t3_label_scope"].asString().find("MSD") == 0,
              "T3 counts MSD-wide labels with artist_keys.tsv");
        check(d2["labels"]["by_tier"]["T3"].asInt() == 81, "one more T3 file");
    }
    // industrial reference block (amendment 16)
    const Json& ir = doc["industrial_reference"];
    check(ir["label"].asString() == "industrial reference, few artists, descriptive" && ir["n"].asInt() == 50 &&
              ir["n_artists"].asInt() == 50 && near(ir["top3_artist_share"], 3.0 / 50) && ir["by_source"]["giga"].asInt() == 20,
          "industrial reference counts");
    check(ir["stats"]["m.a"]["p50"].isNumber() && ir["stats"]["m.a"]["p50_ci"].isArray() && !ir["stats"]["m.a"].contains("p25") &&
              ir["stats"]["m.a"]["n_known"].asInt() == 50,
          "industrial reference: P5, median, P95 with CIs under 100 files");
    // contract fields
    check(doc["schema"].asString() == "mg.lakh.genre_statistics" && doc["schema_version"].asInt() == 1 &&
              doc["rules"]["pinned_sha256"].asString() == plantedPin() && doc["attribution"].asArray().size() == 5 &&
              doc["interpretation"].asString().find("Not a quality measure") != std::string::npos,
          "top-level contract fields");
    for (const char* f : {"n_known", "unknown_share", "p5", "p25", "p50", "p75", "p95", "p5_ci", "p95_ci", "mode_share", "lead_rule"})
        check(rot0["stats"]["m.a"].contains(f), std::string("MG-3706 field ") + f);
    for (const char* f : {"genre", "tier", "eligible", "quantile_rule", "computed_utc", "lead_median_pitch_p50", "spearman"})
        check(rock.contains(f), std::string("MG-3706 genre field ") + f);
}

void determinismCase() {
    const World w = buildWorld();
    const std::string a = lakhstats::render(lakhstats::computeStatistics(inputsOf(w), plantedPin()));
    const std::string b = lakhstats::render(lakhstats::computeStatistics(inputsOf(w), plantedPin()));
    const std::string c = lakhstats::render(lakhstats::computeStatistics(inputsOf(w, false, 4), plantedPin()));
    check(a == b, "two runs give the same bytes");
    check(a == c, "thread count does not change the bytes");
    // Reversed rows are different input bytes, so only the input hashes may differ.
    Json x = lakhstats::computeStatistics(inputsOf(w), plantedPin());
    Json y = lakhstats::computeStatistics(inputsOf(w, true, 4), plantedPin());
    check(x["inputs"]["corpus_sha256"].asString() != y["inputs"]["corpus_sha256"].asString(),
          "reversed corpus hashes differently");
    x["inputs"] = Json(nullptr);
    y["inputs"] = Json(nullptr);
    check(lakhstats::render(x) == lakhstats::render(y), "row order does not change anything but the input hashes");
    check(!a.empty() && a.back() == '\n' && a.find('\r') == std::string::npos, "LF and final newline");
}

bool leaks(const std::string& text, const World& w, std::string& what) {
    for (const Row& r : w.rows)
        for (const std::string& id : {md5(r.n), track(r.n), pathOf(r.n), shaOf(r.n), artist(r.artist) + "\t", artist(r.artist) + "\""}) {
            if (text.find(id) != std::string::npos) {
                what = id;
                return true;
            }
        }
    if (text.find("synthetic-lakh") != std::string::npos) {
        what = "a path";
        return true;
    }
    return false;
}

void noPerSongCase() {
    const World w = buildWorld();
    const Json doc = lakhstats::computeStatistics(inputsOf(w), plantedPin());
    const std::string out = lakhstats::render(doc) + dumps(lakhstats::summaryOf(doc, "x"), Form::Compact);
    std::string what;
    check(!leaks(out, w, what), "output holds an identifier: " + what);
    check(out.find("artist-zq-") == std::string::npos, "output holds an artist key");
}

struct Run {
    int exit = 0;
    std::string out, err;
};

void refusalsCase(const fs::path& tmp) {
    World w;
    for (int i = 0; i < 6; ++i) w.add(2000 + i, i % 5, "Rock").a = i;
    auto write = [&](const std::string& name, const std::string& text) {
        writeBytes(tmp / name, text);
        return pathToUtf8(tmp / name);
    };
    const std::string rules = write("rules.md", kRules), corpus = write("corpus.tsv", corpusText(w)),
                      sel = write("selection.json", kSelection), table = write("table.tsv", tableText(w)),
                      cd2c = write("cd2c.cls", cd2cText(w)), cd2 = write("cd2.cls", cd2Text(w));
    int outN = 0;
    std::string lastOut;
    auto run = [&](std::vector<std::pair<std::string, std::string>> over, std::vector<std::string> extra = {},
                   bool fresh = true) {
        std::vector<std::pair<std::string, std::string>> opts = {
            {"--rules", rules}, {"--corpus", corpus}, {"--selection", sel},     {"--table", table},
            {"--cd2c", cd2c},   {"--cd2", cd2},       {"--computed-utc", "2026-12-18T20:00:00Z"}};
        if (fresh) lastOut = pathToUtf8(tmp / ("out" + std::to_string(outN++) + ".json"));
        opts.emplace_back("--out", lastOut);
        for (auto& o : over) {
            auto it = std::find_if(opts.begin(), opts.end(), [&](const auto& p) { return p.first == o.first; });
            if (o.second == "<drop>") {
                if (it != opts.end()) opts.erase(it);
            } else if (it != opts.end()) {
                it->second = o.second;
            } else {
                opts.push_back(o);
            }
        }
        std::vector<std::string> words = {"lakh-stats"};
        for (auto& o : opts) words.push_back(o.first), words.push_back(o.second);
        for (auto& e : extra) words.push_back(e);
        words.push_back("--json");
        Run r;
        r.exit = runCli(words, r.out, r.err);
        return r;
    };
    auto refused = [&](const Run& r, int exit, const std::string& code, const std::string& what) {
        check(r.exit == exit, what + ": exit " + std::to_string(r.exit));
        check(r.out.find("\"code\": \"" + code + "\"") != std::string::npos, what + ": code " + code + " in " + r.out);
        check(!fs::exists(pathFromUtf8(lastOut)), what + ": no output file");
        std::string id;
        check(!leaks(r.out + r.err, w, id), what + ": message holds an identifier " + id);
    };
    refused(run({{"--computed-utc", "<drop>"}}), kExitUsage, "lakh.usage", "missing computed time");
    refused(run({{"--computed-utc", "2026-12-18 20:00"}}), kExitUsage, "lakh.usage", "malformed computed time");
    refused(run({{"--jobs", "0"}}), kExitUsage, "lakh.usage", "jobs 0");
    refused(run({{"--cd2c", pathToUtf8(tmp / "missing.cls")}}), kExitIo, "lakh.io", "unreadable input");
    refused(run({{"--corpus", write("c_noartist.tsv", corpusText(w, false, false))}}), kExitValidation, "lakh.columns",
            "corpus without artist_key");
    refused(run({{"--selection", write("s_bad.json", "{\"schema\": \"other\"}")}}), kExitValidation, "lakh.columns",
            "selection schema");
    refused(run({{"--table", write("t_badhead.tsv", "file\tsha256\n")}}), kExitValidation, "lakh.columns", "table header");
    {
        World x = w;
        x.add(2100, 1, "Rock");
        refused(run({{"--corpus", write("c_extra.tsv", corpusText(x))}}), kExitValidation, "lakh.join", "a corpus row without a table row");
    }
    {
        // the GigaMIDI source in the combined corpus
        World g = w;
        g.next = 9000;  // file ids apart from the Lakh rows
        g.giga(2000, 0, "Rock", "G1").a = 1;
        const std::string gc = write("g_corpus.tsv", corpusText(g)), gs = write("g_sel.json", kGigaSelection),
                          gt = write("g_table.tsv", tableText(g, false, true));
        refused(run({}, {"--selection", gs}), kExitUsage, "lakh.usage", "selection given twice, table once");
        refused(run({}, {"--selection", sel, "--table", table}), kExitValidation, "lakh.join", "two lakh sources");
        refused(run({{"--corpus", gc}}), kExitValidation, "lakh.join", "giga rows without a giga selection and table");
        World d = w;
        d.giga(2000, 0, "Rock", "G1").n = w.rows[0].n;  // the same file (sha256) as the first Lakh row
        refused(run({{"--corpus", write("d_corpus.tsv", corpusText(d))}}, {"--selection", gs, "--table", gt}), kExitValidation,
                "lakh.join", "a sha256 in both sources");
        World b = w;
        b.next = 9000;
        b.giga(2000, 0, "Rock", "T1");
        refused(run({{"--corpus", write("b_corpus.tsv", corpusText(b))}}, {"--selection", gs, "--table", gt}), kExitValidation,
                "lakh.columns", "a giga row without a G tier");
        World v = w;
        v.rows[1].artist = v.rows[0].artist;  // same group as row 0
        v.rows[1].keyPrefix = "the ";         // but a different key
        v.rows[1].fold = (v.rows[0].fold + 1) % 5;
        refused(run({{"--corpus", write("v_corpus.tsv", corpusText(v))}}), kExitValidation, "lakh.fold", "an artist group with two folds");
        refused(run({{"--corpus", gc}}, {"--selection", gs, "--table", gt}), kExitValidation, "lakh.rules",
                "two sources reach the rules check");
    }
    {
        std::string c = corpusText(w);
        c += c.substr(c.find('\n') + 1, c.find('\n', c.find('\n') + 1) - c.find('\n'));
        refused(run({{"--corpus", write("c_dup.tsv", c)}}), kExitValidation, "lakh.join", "a repeated path");
    }
    {
        std::string t = tableText(w);
        const auto pos = t.rfind(w.scorer);
        t.replace(pos, w.scorer.size(), "deadbeef");
        refused(run({{"--table", write("t_scorer.tsv", t)}}), kExitValidation, "lakh.scorer", "scorer differs");
    }
    {
        World x = w;
        x.rows[0].fold = 7;
        refused(run({{"--corpus", write("c_fold7.tsv", corpusText(x))}}), kExitValidation, "lakh.fold", "fold 7");
        World y = w;
        y.rows[1].artist = y.rows[0].artist;
        y.rows[1].fold = (y.rows[0].fold + 1) % 5;
        refused(run({{"--corpus", write("c_twofolds.tsv", corpusText(y))}}), kExitValidation, "lakh.fold", "artist with two folds");
        std::string c = corpusText(w);
        const std::string key = "\t" + artist(w.rows[0].artist) + "\t";
        c.replace(c.find(key), key.size(), "\t\t");
        refused(run({{"--corpus", write("c_noartistkey.tsv", c)}}), kExitValidation, "lakh.fold", "empty artist key");
    }
    refused(run({}), kExitValidation, "lakh.rules", "planted rules file");
    // an existing output is refused without --replace
    writeBytes(tmp / "exists.json", "x");
    lastOut = pathToUtf8(tmp / "exists.json");
    Run e = run({}, {}, false);
    check(e.exit == kExitRefused && e.out.find("lakh.output_exists") != std::string::npos, "existing output refused");
    check(readBytes(tmp / "exists.json").value_or("") == "x", "existing output untouched");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string name = argv[1];
    mgtest::ScopedTempDir tmp("mg_lakh_stats_" + name + "_");
    if (tmp.path().empty()) return 2;
    if (name == "rules") rulesCase();
    else if (name == "determinism") determinismCase();
    else if (name == "no_per_song") noPerSongCase();
    else if (name == "refusals") refusalsCase(tmp.path());
    else return 2;
    if (failures == 0) std::cout << "lakh_stats " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
