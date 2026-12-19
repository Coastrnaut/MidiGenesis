// MG-3706 (US1, US2, US4; SC-002, SC-003, SC-009) and the MG-3707 guard (FR-015) on planted, synthetic inputs only: the
// side-file conversion and declaration reader, the section 12 family rule and round-robin order, the Spearman clusters,
// the statistics reader (MG-3705 contract, rotation 0) and its named refusals, the aggregate screen rules, the builder and
// its refusals, the range profile reader, one-sided scoring (hand values, half a width outside = 0.5, a 1,000-move sweep
// toward the median with no rise, unknown = 0) and the range.not_gated guard. `declare SIDES OUT` writes the declaration
// resource from research's side file (used once to produce resources/analysis/range/declaration-v1.json).
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/chart_headroom.h"
#include "midigenesis/evolution/campaign.h"
#include "midigenesis/evolution/staged_campaign.h"
#include "midigenesis/analysis/lead_map.h"
#include "midigenesis/analysis/range_profile.h"
#include "midigenesis/core/project.h"

namespace {

namespace an = mg::analysis;
using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

#define RP_CHECK(x) do { if (!(x)) { std::printf("range_profile_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

const char* kSides =
    "metric_id\tside\treason\n"
    "pitch.a\thigh\ttoo many pitch classes\n"
    "form.a\tlow\tno form\n"
    "rhythm.a\tlow\tno groove\n"
    "texture.a\thigh\tcrowded\n"
    "form.b\tlow\tno form b\n"
    "rhythm.b\thigh\tbusy\n"
    "expression.x\texcluded\tvelocity\n"
    "texture.b\tlow\tthin\n"
    "pitch.b\tlow\tnarrow\n"
    "form.c\thigh\tcluttered form\n"
    "rhythm.c\tlow\tno pulse\n"
    "harmony.h\tnone\tstyle-dependent\n"
    "texture.c\tlow\tbare\n"
    "pitch.c\thigh\twide\n";

int declaration() {
    const std::string sha = mg::sha256Hex(std::string(kSides));
    auto doc = an::convertSidesTable(kSides, sha, "planted.tsv", "0000000000", "2026-12-18T16:44:55Z");
    RP_CHECK(doc.ok());
    RP_CHECK(an::convertSidesTable(kSides, sha, "planted.tsv", "0000000000", "2026-12-18T16:44:55Z").value() == doc.value());
    auto d = an::readRangeDeclaration(doc.value());
    RP_CHECK(d.ok() && d->terms.size() == 12 && d->notTerms.size() == 2 && d->sha256 == mg::sha256Hex(doc.value()));
    RP_CHECK(d->terms[0].metric == "pitch.a" && d->terms[0].side == "upper" && d->terms[0].family == "melody" && d->terms[0].position == 1);
    RP_CHECK(d->terms[1].side == "lower" && d->terms[1].family == "form" && d->terms[1].reason == "no form");
    RP_CHECK(d->notTerms[0].first == "expression.x" && d->notTerms[0].second == "excluded");
    // Refusals: wrong sha256, repeated metric, unknown side, empty reason.
    RP_CHECK(an::convertSidesTable(kSides, std::string(64, '0'), "p", "c", "t").error().code == "range.declaration");
    const std::string rep = std::string(kSides) + "pitch.a\tlow\tagain\n";
    RP_CHECK(an::convertSidesTable(rep, mg::sha256Hex(rep), "p", "c", "t").error().message.find("repeats") != std::string::npos);
    const std::string bad = "metric_id\tside\treason\nx.y\tsideways\tr\n";
    RP_CHECK(!an::convertSidesTable(bad, mg::sha256Hex(bad), "p", "c", "t").ok());
    const std::string empty = "metric_id\tside\treason\nx.y\tlow\t\n";
    RP_CHECK(!an::convertSidesTable(empty, mg::sha256Hex(empty), "p", "c", "t").ok());
    // Family rule (section 12): named ids before prefixes.
    RP_CHECK(an::rangeFamilyOf("arrangement.section_contrast") == "form" && an::rangeFamilyOf("song.section_contrast") == "form");
    RP_CHECK(an::rangeFamilyOf("seam.x") == "form" && an::rangeFamilyOf("longform.x") == "form");
    RP_CHECK(an::rangeFamilyOf("groove.x") == "groove" && an::rangeFamilyOf("rhythm.x") == "groove");
    RP_CHECK(an::rangeFamilyOf("melody.motif_recurrence") == "development" && an::rangeFamilyOf("interval.longest_repeat") == "development");
    RP_CHECK(an::rangeFamilyOf("development.x") == "development");
    RP_CHECK(an::rangeFamilyOf("arrangement.polyphony") == "texture" && an::rangeFamilyOf("texture.x") == "texture");
    RP_CHECK(an::rangeFamilyOf("song.melody_climax") == "tension_harmony" && an::rangeFamilyOf("voice.x") == "tension_harmony");
    RP_CHECK(an::rangeFamilyOf("tension.x") == "tension_harmony" && an::rangeFamilyOf("harmony.x") == "tension_harmony");
    RP_CHECK(an::rangeFamilyOf("melody.range_usage") == "melody" && an::rangeFamilyOf("interval.x") == "melody" && an::rangeFamilyOf("pitch.x") == "melody");
    RP_CHECK(an::rangeFamilyOf("audio.x") == "other");
    return 0;
}

int order() {
    const std::string sha = mg::sha256Hex(std::string(kSides));
    auto d = an::readRangeDeclaration(an::convertSidesTable(kSides, sha, "p", "c", "2026-12-18T16:44:55Z").value());
    RP_CHECK(d.ok());
    // Rounds over form, groove, development (empty), texture, tension/harmony (empty), melody.
    const auto o = an::sectionTwelveOrder(d->terms);
    const std::vector<std::string> want = {"form.a", "rhythm.a", "texture.a", "pitch.a", "form.b", "rhythm.b", "texture.b", "pitch.b",
                                           "form.c", "rhythm.c", "texture.c", "pitch.c"};
    RP_CHECK(o == want);
    // Clusters: form.a ~ rhythm.a (0.9) keeps form.a; texture.b ~ pitch.c (-0.95) keeps texture.b; 0.8 exactly is no
    // edge; a missing pair is no edge and is listed.
    std::map<std::string, std::optional<double>> rho;
    for (std::size_t i = 0; i < want.size(); ++i)
        for (std::size_t j = i + 1; j < want.size(); ++j) rho[std::min(want[i], want[j]) + "|" + std::max(want[i], want[j])] = 0.1;
    rho["form.a|rhythm.a"] = 0.9;
    rho["pitch.c|texture.b"] = -0.95;
    rho["form.b|rhythm.b"] = 0.8;
    rho.erase("form.c|rhythm.c");
    std::vector<std::string> missing;
    const auto kept = an::clusterWinners(o, o, rho, &missing);
    RP_CHECK(kept == (std::vector<std::string>{"form.a", "texture.a", "pitch.a", "form.b", "rhythm.b", "texture.b", "pitch.b",
                                               "form.c", "rhythm.c", "texture.c"}));
    RP_CHECK(missing == std::vector<std::string>{"form.c|rhythm.c"});
    // The first 8 cluster survivors make the profile.
    RP_CHECK(std::vector<std::string>(kept.begin(), kept.begin() + 8) ==
             (std::vector<std::string>{"form.a", "texture.a", "pitch.a", "form.b", "rhythm.b", "texture.b", "pitch.b", "form.c"}));
    // A chain a~b~c joins one component even when a and c are not close.
    rho["form.a|form.b"] = 0.85;
    rho["form.b|texture.a"] = 0.85;
    const auto chain = an::clusterWinners(o, {"form.a", "texture.a", "form.b"}, rho);
    RP_CHECK(chain == std::vector<std::string>{"form.a"});
    return 0;
}

Json stat(double p5, double p25, double p50, double p75, double p95, double unknown = 0.0, double mode = 0.1, Json lead = Json()) {
    return JsonObject{{"n_known", 1000}, {"n_unknown", 0}, {"unknown_share", unknown}, {"mode_share", mode}, {"lead_rule", lead},
                      {"p5", p5}, {"p25", p25}, {"p50", p50}, {"p75", p75}, {"p95", p95},
                      {"p5_ci", JsonArray{p5 - 0.01, p5 + 0.01}}, {"p25_ci", Json()}, {"p50_ci", Json()}, {"p75_ci", Json()},
                      {"p95_ci", JsonArray{p95 - 0.01, p95 + 0.01}}};
}

std::string statistics(const std::string& computed = "2026-12-19T00:00:00Z", bool sources = false) {
    JsonObject stats{{"form.a", stat(0.2, 0.4, 0.5, 0.6, 0.8)},        {"texture.a", stat(0.1, 0.3, 0.4, 0.5, 0.7)},
                     {"pitch.a", stat(0.3, 0.5, 0.6, 0.7, 0.9)},       {"form.b", stat(0.2, 0.3, 0.4, 0.5, 0.6)},
                     {"rhythm.a", stat(0.1, 0.2, 0.3, 0.4, 0.5, 0.2)},  {"rhythm.b", stat(0.1, 0.3, 0.3, 0.3, 0.5)},
                     {"texture.b", stat(0.1, 0.2, 0.3, 0.4, 0.5, 0.0, 0.9)}};
    Json rot0 = JsonObject{{"rotation", 0}, {"held_out_fold", 0}, {"fit_folds", JsonArray{1, 2, 3, 4}}, {"n_fit", 800}, {"heldout_n", 200},
                           {"fit_too_small", false}, {"stats", stats}};
    if (sources)  // two sources: lakh's own P5 of form.a inside the pooled CI [0.19, 0.21], giga's outside
        rot0["by_source"] = JsonObject{
            {"lakh", JsonObject{{"n", 500}, {"stats", JsonObject{{"form.a", JsonObject{{"n_known", 500}, {"p5", 0.2}, {"p95", 0.8}}}}}}},
            {"giga", JsonObject{{"n", 300}, {"stats", JsonObject{{"form.a", JsonObject{{"n_known", 300}, {"p5", 0.5}, {"p95", 0.9}}},
                                                                 {"pitch.a", JsonObject{{"n_known", 300}, {"p5", 0.3}, {"p95", 0.95}}}}}}}};
    Json rock = JsonObject{{"genre", "Rock"}, {"status", "profile"}, {"eligible", true}, {"tier", "T1"}, {"n", 1000},
                           {"quantile_rule", "hyndman_fan_7"}, {"computed_utc", computed}, {"stats", stats},
                           {"rotations", JsonArray{rot0}}, {"lead_median_pitch_p50", 71.5},
                           {"spearman", JsonObject{{"form.a|texture.a", 0.2}, {"form.a|pitch.a", 0.1}, {"pitch.a|texture.a", 0.3}}}};
    Json metal = JsonObject{{"genre", "Metal"}, {"status", "descriptive"}, {"eligible", false}, {"tier", Json()},
                            {"quantile_rule", "hyndman_fan_7"}, {"computed_utc", computed}};
    Json doc = JsonObject{{"schema", "mg.lakh.genre_statistics"}, {"schema_version", 1}, {"quantile_rule", "hyndman_fan_7"},
                          {"computed_utc", computed}, {"attribution", JsonArray{JsonObject{{"id", "S1261"}, {"name", "Lakh MIDI Dataset"}}}},
                          {"genres", JsonObject{{"Rock", rock}, {"Metal", metal}}}};
    return doc.dump(2) + "\n";
}

std::string declarationDoc(const std::string& declared = "2026-12-18T16:44:55Z") {
    return an::convertSidesTable(kSides, mg::sha256Hex(std::string(kSides)), "p", "c", declared).value();
}

int stats() {
    const std::string text = statistics();
    auto s = an::readGenreStatistics(text, "Rock");
    RP_CHECK(s.ok() && s->eligible && s->tier == "T1" && s->nFit == 800 && s->quantileRule == "hyndman_fan_7");
    RP_CHECK(s->leadMedianPitchP50 == 71.5 && s->spearman.at("form.a|texture.a") == 0.2 && s->sha256 == mg::sha256Hex(text));
    RP_CHECK(s->metrics.at("form.a").p5 == 0.2 && std::abs(s->metrics.at("form.a").p95Ci->second - 0.81) < 1e-12);
    auto metal = an::readGenreStatistics(text, "Metal");
    RP_CHECK(metal.ok() && !metal->eligible);
    RP_CHECK(an::readGenreStatistics(text, "Jazz").error().code == "range.genre_unknown");
    // A missing field is a named refusal, never a default.
    Json j = Json::parse(text).value();
    j["genres"]["Rock"].mutObject().erase("spearman");
    auto miss = an::readGenreStatistics(j.dump(2), "Rock");
    RP_CHECK(!miss.ok() && miss.error().code == "range.statistics_field" && miss.error().message.find("spearman") != std::string::npos);
    Json k = Json::parse(text).value();
    k["genres"]["Rock"]["rotations"].mutArray()[0]["stats"]["form.a"].mutObject().erase("p95_ci");
    miss = an::readGenreStatistics(k.dump(2), "Rock");
    RP_CHECK(!miss.ok() && miss.error().message.find("Rock metric form.a: no field p95_ci") != std::string::npos);
    return 0;
}

int screen() {
    auto s = an::readGenreStatistics(statistics(), "Rock").value();
    // S2 unknown share, S3 IQR and mode share.
    RP_CHECK(an::rangeDistributionRules("form.a", s)[0].result == "pass" && an::rangeDistributionRules("form.a", s)[1].result == "pass");
    RP_CHECK(an::rangeDistributionRules("rhythm.a", s)[0].result == "fail");   // unknown 20%
    RP_CHECK(an::rangeDistributionRules("rhythm.b", s)[1].result == "fail");   // IQR 0
    RP_CHECK(an::rangeDistributionRules("texture.b", s)[1].result == "fail");  // mode 90%
    RP_CHECK(an::rangeDistributionRules("nothing.x", s)[0].result == "fail");
    // S1, S8, S9 from E-41.
    auto card = [](const std::string& id, JsonObject rel) { return Json(JsonObject{{"metric", id}, {"relations", rel}}); };
    JsonObject good{{"transpose", "holds"}, {"tempo_scale", "holds"}, {"velocity_scale", "holds"}, {"time_shift:ticks", "holds"}};
    JsonObject shift = good, vel = good, tr = good;
    shift["time_shift:bars"] = "fails";
    vel.erase("velocity_scale");
    tr["transpose"] = "fails";
    Json e41 = JsonObject{{"metrics", JsonArray{card("form.a", good), card("form.b", shift), card("texture.a", vel), card("pitch.a", tr),
                                                card("rhythm.leap_recovery", good), card("expression.x", good)}}};
    auto r = an::rangeE41Rules("form.a", e41);
    RP_CHECK(r[0].result == "pass" && r[1].result == "pass" && r[2].result == "pass");
    RP_CHECK(an::rangeE41Rules("form.b", e41)[0].result == "fail");
    RP_CHECK(an::rangeE41Rules("texture.a", e41)[1].result == "fail");
    RP_CHECK(an::rangeE41Rules("pitch.a", e41)[2].result == "fail");
    RP_CHECK(an::rangeE41Rules("rhythm.leap_recovery", e41)[0].result == "fail");
    RP_CHECK(an::rangeE41Rules("expression.x", e41)[0].result == "fail");
    RP_CHECK(an::rangeE41Rules("absent.x", e41)[2].result == "fail");
    // S7: lead-lane metrics need the declared lead rule.
    s.metrics["melody.m"] = s.metrics["form.a"];
    RP_CHECK(an::rangeChartOnlyRule("melody.m", s).result == "fail");
    s.metrics["melody.m"].leadRule = "mg3706-highest-median-30pct-v1";
    RP_CHECK(an::rangeChartOnlyRule("melody.m", s).result == "pass");
    s.metrics["melody.m"].leadRule = "other-rule";
    RP_CHECK(an::rangeChartOnlyRule("melody.m", s).result == "fail");
    RP_CHECK(an::rangeChartOnlyRule("form.a", s).result == "pass");
    return 0;
}

std::string screenDoc(const std::string& decl, const std::string& stats, std::vector<std::string> kept, const std::string& genre = "Rock") {
    JsonArray k;
    for (auto& m : kept) k.push_back(m);
    Json j = JsonObject{{"schema", "mg.range_screen/1"}, {"genre", genre}, {"declaration_sha256", mg::sha256Hex(decl)},
                        {"statistics_sha256", mg::sha256Hex(stats)}, {"e41_sha256", std::string(64, 'e')}, {"kept_order", k}};
    return j.dump(2) + "\n";
}

// Research-datasets.md: the descriptive per-source block on a synthetic two-source file. A source whose own bound
// falls outside the pooled CI is flagged; the term stays and the bound is the pooled one.
int sources() {
    const std::string decl = declarationDoc(), st = statistics("2026-12-19T00:00:00Z", true);
    auto s = an::readGenreStatistics(st, "Rock");
    RP_CHECK(s.ok() && s->metrics.at("form.a").bySource.size() == 2 && s->metrics.at("form.a").bySource.at("giga").p5 == 0.5);
    an::RangeBuildInput in{decl, st, screenDoc(decl, st, {"form.a", "texture.a", "pitch.a"}), std::string(64, 'e'), "Rock"};
    auto doc = an::buildRangeProfile(in);
    RP_CHECK(doc.ok());
    Json j = Json::parse(doc.value()).value();
    const Json& fa = j["terms"].asArray()[0];
    RP_CHECK(fa["metric"].asString() == "form.a" && fa["bound"].asDouble() == 0.2);
    RP_CHECK(fa["by_source"]["lakh"]["n_known"].asInt() == 500 && !fa["by_source"]["lakh"]["outside_pooled_ci"].asBool());
    RP_CHECK(fa["by_source"]["giga"]["p5"].asDouble() == 0.5 && fa["by_source"]["giga"]["outside_pooled_ci"].asBool());
    RP_CHECK(fa["source_flags"].size() == 1 && fa["source_flags"].asArray()[0].asString() == "giga");
    const Json& pa = j["terms"].asArray()[2];  // pitch.a upper: giga's P95 0.95 outside [0.89, 0.91]
    RP_CHECK(pa["metric"].asString() == "pitch.a" && pa["by_source"]["giga"]["outside_pooled_ci"].asBool() && pa["bound"].asDouble() == 0.9);
    RP_CHECK(j["terms"].size() == 3);  // flagged terms are never dropped
    // Report wording: a genre with at least 85% of its files from one source is labelled; level shown; never scored.
    RP_CHECK(an::rangeSourceDominance({{"giga", 625}, {"lakh", 104}}) == "single-source dominated: GigaMIDI");
    RP_CHECK(an::rangeSourceDominance({{"giga", 85}, {"lakh", 15}}) == "single-source dominated: GigaMIDI");
    RP_CHECK(an::rangeSourceDominance({{"giga", 84}, {"lakh", 16}}).empty() && an::rangeSourceDominance({}).empty());
    RP_CHECK(!j.contains("source_dominance"));  // no n_by_source in this file: the document is unchanged
    {
        Json sd = Json::parse(st).value();
        sd["genres"]["Rock"]["n_by_source"] = JsonObject{{"giga", 258}, {"lakh", 5}};
        const std::string st2 = sd.dump(2) + "\n";
        auto d2 = an::buildRangeProfile({decl, st2, screenDoc(decl, st2, {"form.a", "texture.a", "pitch.a"}), std::string(64, 'e'), "Rock"});
        RP_CHECK(d2.ok());
        Json j2 = Json::parse(d2.value()).value();
        RP_CHECK(j2["source_dominance"]["label"].asString() == "single-source dominated: GigaMIDI" && j2["terms"] == j["terms"]);
        auto p2 = an::readRangeProfileDocument(d2.value());
        RP_CHECK(p2.ok() && p2->rangeSourceNote == "single-source dominated: GigaMIDI" && p2->rangeLevel == "T1");
        Json m = JsonObject{{"form.a", 0.5}, {"texture.a", 0.5}, {"pitch.a", 0.5}};
        Json r2 = an::rangeTermReport(m, p2.value(), an::RangeGateState{});
        Json r1 = an::rangeTermReport(m, an::readRangeProfileDocument(doc.value()).value(), an::RangeGateState{});
        RP_CHECK(r2["source_note"].asString() == "single-source dominated: GigaMIDI" && r2["level"].asString() == "T1");
        RP_CHECK(r2["composite"] == r1["composite"] && !r1.contains("source_note"));
        // MG-3705's own field decides when present (amendment 19): a name labels, null clears the computed label.
        sd["genres"]["Rock"]["single_source_dominated"] = "Lakh";
        const std::string st3 = sd.dump(2) + "\n";
        auto d3 = an::buildRangeProfile({decl, st3, screenDoc(decl, st3, {"form.a", "texture.a", "pitch.a"}), std::string(64, 'e'), "Rock"});
        RP_CHECK(d3.ok() && Json::parse(d3.value()).value()["source_dominance"]["label"].asString() == "single-source dominated: Lakh");
        sd["genres"]["Rock"]["single_source_dominated"] = Json();
        sd["genres"]["Rock"]["top3_artist_share"] = 0.2;
        sd["genres"]["Rock"]["concentration"] = Json();
        const std::string st4 = sd.dump(2) + "\n";
        auto d4 = an::buildRangeProfile({decl, st4, screenDoc(decl, st4, {"form.a", "texture.a", "pitch.a"}), std::string(64, 'e'), "Rock"});
        RP_CHECK(d4.ok() && !Json::parse(d4.value()).value().contains("source_dominance"));
    }
    // The block is descriptive: the profile reads and scores the same with or without it.
    an::RangeBuildInput plain = in;
    plain.statisticsText = statistics();
    plain.screenText = screenDoc(decl, plain.statisticsText, {"form.a", "texture.a", "pitch.a"});
    auto a = an::readRangeProfileDocument(doc.value()), b = an::readRangeProfileDocument(an::buildRangeProfile(plain).value());
    RP_CHECK(a.ok() && b.ok() && a->sides == b->sides && a->bounds == b->bounds && a->widths == b->widths);
    return 0;
}

// Amendment 15 (decision 257): the primary (cap 8) and the candidate range-<genre>-c16 (cap 16) from the same
// statistics and the same section 12 order; the candidate's first 8 terms equal the primary's; it is never a target and
// never becomes the lock by itself; diagnostics flag every screened metric and never change the score.
int candidate() {
    std::string sides = "metric_id\tside\treason\n";
    const char* fams[] = {"form", "rhythm", "texture", "pitch"};
    std::vector<std::string> ids;
    for (int i = 0; i < 20; ++i) {
        const std::string id = std::string(fams[i % 4]) + ".w" + std::to_string(i);
        ids.push_back(id);
        sides += id + "\t" + (i % 2 ? "high" : "low") + "\tplanted\n";
    }
    const std::string decl = an::convertSidesTable(sides, mg::sha256Hex(sides), "p", "c", "2026-12-18T16:44:55Z").value();
    Json st = Json::parse(statistics()).value();
    JsonObject wide;
    for (int i = 0; i < 20; ++i) wide[ids[i]] = stat(0.1 + i * 0.01, 0.3, 0.4, 0.5, 0.7 + i * 0.01);
    st["genres"]["Rock"]["rotations"].mutArray()[0]["stats"] = Json(wide);
    st["genres"]["Rock"]["spearman"] = Json::object();
    const std::string stats = st.dump(2) + "\n";
    JsonArray kept, cand, screened;
    for (int i = 0; i < 20; ++i) {
        if (i < 8) kept.push_back(ids[i]);
        if (i < 16) cand.push_back(ids[i]);
        if (i < 18) screened.push_back(ids[i]);  // two metrics fail the screen
    }
    Json scr = JsonObject{{"schema", "mg.range_screen/1"}, {"genre", "Rock"}, {"declaration_sha256", mg::sha256Hex(decl)},
                          {"statistics_sha256", mg::sha256Hex(stats)}, {"e41_sha256", std::string(64, 'e')}, {"kept_order", kept},
                          {"candidate_order", cand}, {"screened", screened}};
    an::RangeBuildInput in{decl, stats, scr.dump(2) + "\n", std::string(64, 'e'), "Rock"};
    auto primary = an::buildRangeProfile(in);
    RP_CHECK(primary.ok());
    an::RangeBuildInput in16 = in;
    in16.termCap = 16;
    auto cand16 = an::buildRangeProfile(in16);
    RP_CHECK(cand16.ok());
    Json a = Json::parse(primary.value()).value(), b = Json::parse(cand16.value()).value();
    RP_CHECK(a["name"].asString() == "range-rock" && b["name"].asString() == "range-rock-c16");
    RP_CHECK(a["terms"].size() == 8 && b["terms"].size() == 16 && a["term_cap"].asInt() == 8 && b["term_cap"].asInt() == 16);
    for (std::size_t i = 0; i < 8; ++i) RP_CHECK(a["terms"].asArray()[i] == b["terms"].asArray()[i]);  // first 8 equal
    RP_CHECK(a["diagnostics"].size() == 18 && b["diagnostics"] == a["diagnostics"]);
    an::RangeBuildInput bad = in;
    bad.termCap = 12;
    RP_CHECK(an::buildRangeProfile(bad).error().code == "range.declaration");
    an::RangeBuildInput adopt = in16;
    adopt.adopt = true;  // the owner adoption step builds the 16 terms under the primary name
    const std::string adopted = an::buildRangeProfile(adopt).value();
    RP_CHECK(Json::parse(adopted).value()["name"].asString() == "range-rock");
    const std::string adoptedSha = mg::sha256Hex(adopted);
    auto P = an::readRangeProfileDocument(primary.value()).value(), Q = an::readRangeProfileDocument(cand16.value()).value();
    RP_CHECK(P.sides.size() == 8 && Q.sides.size() == 16 && an::rangeCandidateName("range-rock-c16") && !an::rangeCandidateName("range-rock"));
    // Never a target and never the lock by itself, even with a passing record of its own.
    auto rec = [](const std::string& sha, const char* res) {
        JsonObject o{{"profile_sha256", sha}, {"verdict", "pass"}, {"agreement", "pass"}, {"locked_utc", "2026-12-21"}};
        if (res) o["profile_resource"] = res;
        return Json(JsonArray{Json(std::move(o))});
    };
    auto gate = [](Json records) { return Json(JsonObject{{"schema", "mg.range_gate/1"}, {"records", records}}).dump(); };
    const std::map<std::string, std::string> docs{{"analysis.profile.range-rock", primary.value()},
                                                  {"analysis.profile.range-rock-c16", cand16.value()},
                                                  {"analysis.profile.range-rock.next", adopted}};
    RP_CHECK(an::rangeLatestLockedBy("range-rock-c16", gate(rec(Q.sha256, nullptr)), docs).error().code == "range.candidate_not_target");
    RP_CHECK(an::rangeLatestLockedBy("range-rock", gate(rec(Q.sha256, "analysis.profile.range-rock-c16")), docs).error().code == "range.not_gated");
    auto locked = an::rangeLatestLockedBy("range-rock", gate(rec(P.sha256, nullptr)), docs);
    RP_CHECK(locked.ok() && locked->sha256 == P.sha256);
    // Running work keeps its lock: the old sha still resolves after a later lock replaces it.
    Json two = rec(P.sha256, nullptr);
    two.push(rec(adoptedSha, "analysis.profile.range-rock.next").asArray()[0]);
    RP_CHECK(an::rangeLatestLockedBy("range-rock", gate(two), docs)->sha256 == adoptedSha);  // the adopted lock is latest
    RP_CHECK(an::rangeLockedBySha256By("range-rock", P.sha256, gate(two), docs)->sha256 == P.sha256);
    RP_CHECK(an::rangeLockedBySha256By("range-rock", std::string(64, 'f'), gate(two), docs).error().code == "range.not_gated");
    // Decision 259: an industrial block is never a profile source, even when marked eligible; no range-industrial name
    // is selectable; a descriptive-only block is refused.
    Json ind = st;
    ind["genres"]["Industrial"] = ind["genres"]["Rock"];
    ind["genres"]["Industrial"]["genre"] = "Industrial";
    const std::string indText = ind.dump(2) + "\n";
    Json iscr = scr;
    iscr["genre"] = "Industrial";
    iscr["statistics_sha256"] = mg::sha256Hex(indText);
    an::RangeBuildInput iin{decl, indText, iscr.dump(2) + "\n", std::string(64, 'e'), "Industrial"};
    RP_CHECK(an::buildRangeProfile(iin).error().code == "range.genre_ineligible");
    ind["genres"]["Industrial"]["eligible"] = false;
    ind["genres"]["Industrial"]["status"] = "descriptive";
    an::RangeBuildInput din = iin;
    din.statisticsText = ind.dump(2) + "\n";
    RP_CHECK(an::buildRangeProfile(din).error().code == "range.genre_ineligible");
    RP_CHECK(an::embeddedRangeProfile("range-industrial").error().code == "range.genre_ineligible");
    RP_CHECK(an::rangeLatestLockedBy("range-industrial", std::nullopt, {}).error().code == "range.genre_ineligible");
    RP_CHECK(an::weightProfileFor("range-industrial").error().code == "range.genre_ineligible");
    // A prototype screen (S4/S5 not run) builds a profile marked prototype that never locks, even with a passing record.
    Json pscr = scr;
    pscr["prototype"] = true;
    an::RangeBuildInput pin = in;
    pin.screenText = pscr.dump(2) + "\n";
    const std::string proto = an::buildRangeProfile(pin).value();
    RP_CHECK(Json::parse(proto).value()["prototype"].asBool() && !a["prototype"].asBool());
    const std::map<std::string, std::string> pdocs{{"analysis.profile.range-rock", proto}};
    RP_CHECK(an::rangeLatestLockedBy("range-rock", gate(rec(mg::sha256Hex(proto), nullptr)), pdocs).error().code == "range.not_gated");
    RP_CHECK(an::rangeLockedBySha256By("range-rock", mg::sha256Hex(proto), gate(rec(mg::sha256Hex(proto), nullptr)), pdocs).error().code == "range.not_gated");
    // Diagnostics: one flag per screened metric on its one side; the composite is unchanged.
    Json metrics = Json::object();
    for (int i = 0; i < 20; ++i) metrics[ids[i]] = i == 0 ? 0.0 : i == 1 ? 0.99 : 0.45;
    const auto gs = an::RangeGateState{};
    Json plain = an::rangeTermReport(metrics, P, gs), diag = an::rangeTermReport(metrics, P, gs, a["diagnostics"]);
    RP_CHECK(plain["composite"] == diag["composite"] && plain["terms"] == diag["terms"] && !plain.contains("diagnostics"));
    RP_CHECK(diag["diagnostics"].size() == 18);
    const Json& d0 = diag["diagnostics"].asArray()[0];
    const Json& d1 = diag["diagnostics"].asArray()[1];
    const Json& d2 = diag["diagnostics"].asArray()[2];
    RP_CHECK(d0["flag"].asString() == "below P5" && d0["label"].asString() == an::kRangeDiagnosticLabel);
    RP_CHECK(d1["flag"].asString() == "above P95" && d2["flag"].asString() == "inside");
    return 0;
}

int build() {
    const std::string decl = declarationDoc(), st = statistics();
    an::RangeBuildInput in{decl, st, screenDoc(decl, st, {"form.a", "texture.a", "pitch.a", "form.b"}), std::string(64, 'e'), "Rock"};
    auto doc = an::buildRangeProfile(in);
    RP_CHECK(doc.ok());
    RP_CHECK(an::buildRangeProfile(in).value() == doc.value());  // byte-identical rerun
    Json j = Json::parse(doc.value()).value();
    RP_CHECK(j["schema"].asString() == "mg.range_profile/1" && j["name"].asString() == "range-rock" && j["version"].asString() == "range-rock");
    RP_CHECK(j["disclaimer"].asString() == an::kRangeDisclaimer && j["terms"].size() == 4 && j["quantile_rule"].asString() == "hyndman_fan_7");
    const Json& t0 = j["terms"].asArray()[0];  // form.a lower: bound P5 0.2, width 0.6 - 0.4
    RP_CHECK(t0["metric"].asString() == "form.a" && t0["side"].asString() == "lower" && t0["bound"].asDouble() == 0.2);
    RP_CHECK(std::abs(t0["width"].asDouble() - 0.2) < 1e-15 && std::abs(t0["bound_ci"].asArray()[0].asDouble() - 0.19) < 1e-12);
    const Json& t2 = j["terms"].asArray()[2];  // pitch.a upper: bound P95 0.9
    RP_CHECK(t2["side"].asString() == "upper" && t2["bound"].asDouble() == 0.9);
    RP_CHECK(j["inputs"]["declaration_sha256"].asString() == mg::sha256Hex(decl) && j["inputs"]["statistics_sha256"].asString() == mg::sha256Hex(st));
    // Refusals.
    an::RangeBuildInput late = in;
    late.declarationText = declarationDoc("2026-12-20T00:00:00Z");
    late.screenText = screenDoc(late.declarationText, st, {"form.a", "texture.a", "pitch.a"});
    RP_CHECK(an::buildRangeProfile(late).error().code == "range.declaration_late");
    an::RangeBuildInput metal = in;
    metal.genre = "Metal";
    RP_CHECK(an::buildRangeProfile(metal).error().code == "range.genre_ineligible");
    an::RangeBuildInput few = in;
    few.screenText = screenDoc(decl, st, {"form.a", "texture.a"});
    RP_CHECK(an::buildRangeProfile(few).error().code == "range.too_few_terms");
    an::RangeBuildInput pins = in;
    pins.e41Sha256 = std::string(64, 'f');
    RP_CHECK(an::buildRangeProfile(pins).error().code == "range.screen_pins");
    // Amendment 14: no suffix by default; the suffix stays a parameter.
    an::RangeBuildInput v7 = in;
    v7.version = "v7";
    RP_CHECK(Json::parse(an::buildRangeProfile(v7).value()).value()["version"].asString() == "range-rock-v7");
    RP_CHECK(std::string(an::kRangeDefaultVersion).empty());
    RP_CHECK(an::rangeProfileResourceId("range-rock") == "analysis.profile.range-rock");
    RP_CHECK(an::rangeProfileResourceId("range-hip-hop") == "analysis.profile.range-hip-hop");
    RP_CHECK(j["inputs"]["amended_rules_sha256"].asString() == an::kRangeAmendedRulesSha256);
    RP_CHECK(!j["terms"].asArray()[0].contains("by_source"));  // no per-source block without per-source statistics
    an::RangeBuildInput undeclared = in;
    undeclared.screenText = screenDoc(decl, st, {"form.a", "texture.a", "pitch.a", "harmony.h"});
    RP_CHECK(an::buildRangeProfile(undeclared).error().code == "range.declaration");  // a non-declared metric is never a term
    return 0;
}

const char* kProfile = R"({"schema": "mg.range_profile/1", "name": "range-test", "version": "range-test-v9", "genre": "Test",
 "terms": [{"metric": "a.lo", "side": "lower", "bound": 0.4, "width": 0.2},
           {"metric": "b.hi", "side": "upper", "bound": 0.6, "width": 0.1},
           {"metric": "c.lo", "side": "lower", "bound": 0.0, "width": 0.5}]})";

an::MetricResult metric(const std::string& id, double v, bool unknown = false) {
    an::MetricResult m;
    m.id = id;
    m.value = v;
    m.unknown = unknown;
    return m;
}

int scoring() {
    auto p = an::readRangeProfileDocument(kProfile);
    RP_CHECK(p.ok() && an::rangeProfile(p.value()) && an::profileVersion(p.value()) == "range-test-v9" && p->sha256 == mg::sha256Hex(std::string(kProfile)));
    RP_CHECK(!an::rangeProfile(an::weightProfileFor("funk").value()));
    // Term scores (SC-002, to 1e-12): on the good side 1; half a width outside 0.5; a width or more outside 0.
    RP_CHECK(an::termFit(p.value(), "a.lo", 0.9) == 1.0 && an::termFit(p.value(), "a.lo", 0.4) == 1.0);
    RP_CHECK(std::abs(an::termFit(p.value(), "a.lo", 0.3) - 0.5) < 1e-12 && an::termFit(p.value(), "a.lo", 0.1) == 0.0);
    RP_CHECK(an::termFit(p.value(), "b.hi", 0.0) == 1.0 && std::abs(an::termFit(p.value(), "b.hi", 0.65) - 0.5) < 1e-12);
    RP_CHECK(an::termFit(p.value(), "b.hi", 0.9) == 0.0);
    // Composite: mean over all terms, unknown scores 0 and is listed.
    auto c = an::compositeScore({metric("a.lo", 0.3), metric("b.hi", 0.65), metric("c.lo", 0.0, true)}, p.value());
    RP_CHECK(std::abs(c.score - 1.0 / 3.0) < 1e-12 && c.excluded == std::vector<std::string>{"c.lo"} && std::abs(c.coverage - 2.0 / 3.0) < 1e-12);
    c = an::compositeScore({metric("a.lo", 0.7), metric("b.hi", 0.2), metric("c.lo", 0.9)}, p.value());
    RP_CHECK(c.score == 1.0 && c.coverage == 1.0 && c.excluded.empty());
    c = an::compositeScore({metric("a.lo", 0.7)}, p.value());  // absent metrics are unknown terms
    RP_CHECK(std::abs(c.score - 1.0 / 3.0) < 1e-12 && c.excluded.size() == 2);
    // SC-003: 1,000 moves toward the median from every start never raise a term above its good-side value.
    std::uint64_t x = 88172645463325252ull;
    auto next = [&] { x ^= x << 13; x ^= x >> 7; x ^= x << 17; return static_cast<double>(x % 1000000) / 1000000.0; };
    int rises = 0;
    for (int i = 0; i < 1000; ++i) {
        for (const char* id : {"a.lo", "b.hi"}) {
            const double median = std::string(id) == "a.lo" ? 0.55 : 0.5;
            const double v = next();
            const double moved = v + (median - v) * next();
            const double before = an::termFit(p.value(), id, v), after = an::termFit(p.value(), id, moved);
            const bool goodSide = std::string(id) == "a.lo" ? v >= 0.4 : v <= 0.6;
            if (goodSide && after > before) ++rises;
            if (goodSide && moved != v && after != 1.0) ++rises;
        }
    }
    RP_CHECK(rises == 0);
    // Owner decision 243: the owner-suspect tag is a label only; a tagged profile scores exactly as the untagged one.
    RP_CHECK(an::rangeOwnerSuspectTag("harmony.scale_alignment") == "owner-suspect (decision 243)");
    RP_CHECK(an::rangeOwnerSuspectTag("melody.motif_recurrence") == "owner-suspect (decision 243)");
    RP_CHECK(an::rangeOwnerSuspectTag("harmony.chromaticism") == "owner-suspect (decision 243)" && an::rangeOwnerSuspectTag("a.lo").empty());
    {
        std::string tagged = kProfile;
        tagged.replace(tagged.find("\"bound\": 0.4,"), 13, "\"bound\": 0.4, \"tag\": \"owner-suspect (decision 243)\",");
        auto t = an::readRangeProfileDocument(tagged);
        RP_CHECK(t.ok() && t->sides == p->sides && t->bounds == p->bounds && t->widths == p->widths && t->weights == p->weights);
        for (double v : {0.0, 0.1, 0.3, 0.35, 0.4, 0.7, 1.0}) {
            const std::vector<an::MetricResult> ms = {metric("a.lo", v), metric("b.hi", 1.0 - v), metric("c.lo", v, v > 0.9)};
            const auto a = an::compositeScore(ms, p.value()), b = an::compositeScore(ms, t.value());
            RP_CHECK(a.score == b.score && a.coverage == b.coverage && a.excluded == b.excluded);
        }
    }
    // Reader refusals.
    RP_CHECK(an::readRangeProfileDocument("{}").error().code == "score.unknown_profile");
    std::string twoTerms = kProfile;
    twoTerms.replace(twoTerms.find(",\n           {\"metric\": \"c.lo\""), std::string(",\n           {\"metric\": \"c.lo\", \"side\": \"lower\", \"bound\": 0.0, \"width\": 0.5}").size(), "");
    RP_CHECK(!an::readRangeProfileDocument(twoTerms).ok());
    std::string zero = kProfile;
    zero.replace(zero.find("\"width\": 0.5"), 12, "\"width\": 0.0");
    RP_CHECK(an::readRangeProfileDocument(zero).error().message.find("width") != std::string::npos);
    // Selection only by name. No range profile is built yet: reporting lookups name the missing profile, target lookups
    // refuse with range.not_gated.
    RP_CHECK(an::scoringProfileFor("range-rnb").error().code == "score.unknown_profile");
    RP_CHECK(an::weightProfileFor("range-rnb").error().code == "range.not_gated");
    RP_CHECK(an::scoringProfileFor("funk").ok() && an::scoringProfileFor("funk").value().weights == an::weightProfileFor("funk").value().weights);
    return 0;
}

// FR-024: the reporting-only range report lists every term out of bounds (metric, value, side, bound, owner-suspect tag)
// and says the profile is not gated; it works without a gate record and changes nothing in the analysis report.
int report(const std::string& funkPath) {
    std::string text = R"({"schema": "mg.range_profile/1", "name": "range-test", "version": "range-test-v9", "genre": "Test",
 "terms": [{"metric": "a.lo", "side": "lower", "bound": 0.4, "width": 0.2},
           {"metric": "harmony.scale_alignment", "side": "lower", "bound": 0.95, "width": 0.1},
           {"metric": "b.hi", "side": "upper", "bound": 0.6, "width": 0.1},
           {"metric": "c.lo", "side": "lower", "bound": 0.0, "width": 0.5}]})";
    auto p = an::readRangeProfileDocument(text).value();
    Json metrics = JsonObject{{"a.lo", 0.3}, {"harmony.scale_alignment", 0.9}, {"b.hi", 0.5}, {"c.lo", "unknown"}};
    Json r = an::rangeTermReport(metrics, p, an::RangeGateState{});
    RP_CHECK(r["version"].asString() == "range-test-v9" && !r["gated"].asBool() && r["note"].asString() == an::kRangeNotGatedNote);
    RP_CHECK(r["profile_label"].asString() == "range-test unlocked sha256 " + p.sha256.substr(0, 12));
    RP_CHECK(an::rangeTermReport(metrics, p, an::RangeGateState{true, "not run", "", "2026-12-20"})["profile_label"].asString() ==
             "range-test locked 2026-12-20 sha256 " + p.sha256.substr(0, 12));
    RP_CHECK(r["label"].asString() == an::kRangeUnvalidatedLabel && r["agreement"].isNull());
    RP_CHECK(an::rangeTermReport(metrics, p, an::RangeGateState{true, "not run", ""})["label"].asString() == an::kRangeUnvalidatedLabel);
    RP_CHECK(r["out_of_bounds"].size() == 2 && r["terms"].size() == 4 && r["unknown_terms"].size() == 1);
    const Json& o0 = r["out_of_bounds"].asArray()[0];
    RP_CHECK(o0["metric"].asString() == "a.lo" && o0["value"].asDouble() == 0.3 && o0["side"].asString() == "lower" && o0["bound"].asDouble() == 0.4);
    RP_CHECK(!o0.contains("tag"));
    const Json& o1 = r["out_of_bounds"].asArray()[1];
    RP_CHECK(o1["metric"].asString() == "harmony.scale_alignment" && o1["tag"].asString() == "owner-suspect (decision 243)");
    RP_CHECK(std::abs(r["composite"].asDouble() - (0.5 + 0.5 + 1.0 + 0.0) / 4.0) < 1e-12);
    // Amendment 16: the industrial reference block is reported beside the profile when asked for, labelled, never scored.
    {
        Json st = Json::parse(statistics()).value();
        const std::string plainStats = st.dump(2) + "\n";
        st["industrial_reference"] = JsonObject{{"label", "industrial reference, few artists, descriptive"}, {"n", 50}, {"n_artists", 7},
                                                {"top3_artist_share", 0.6}, {"by_source", JsonObject{{"giga", 20}, {"lakh", 30}}},
                                                {"stats", JsonObject{{"a.lo", JsonObject{{"n_known", 50}, {"p5", 0.35}, {"p50", 0.5}, {"p95", 0.7}}},
                                                                     {"b.hi", JsonObject{{"n_known", 50}, {"p5", 0.1}, {"p50", 0.2}, {"p95", 0.4}}}}}};
        const Json diag = JsonArray{Json(JsonObject{{"metric", "a.lo"}, {"side", "lower"}, {"bound", 0.4}}),
                                    Json(JsonObject{{"metric", "b.hi"}, {"side", "upper"}, {"bound", 0.6}}),
                                    Json(JsonObject{{"metric", "c.lo"}, {"side", "lower"}, {"bound", 0.0}})};
        auto ir = an::rangeIndustrialReference(metrics, st.dump(2) + "\n", diag);
        RP_CHECK(ir.ok() && ir.value()["label"].asString() == an::kIndustrialReferenceLabel && ir.value()["n_artists"].asInt() == 7);
        RP_CHECK(ir.value()["metrics"].size() == 2);  // c.lo is not in the block
        RP_CHECK(ir.value()["metrics"].asArray()[0]["flag"].asString() == "below P5");   // 0.3 < 0.35
        RP_CHECK(ir.value()["metrics"].asArray()[1]["flag"].asString() == "above P95");  // 0.5 > 0.4
        RP_CHECK(an::rangeIndustrialReference(metrics, plainStats, diag).value().isNull());
        RP_CHECK(an::rangeIndustrialReference(metrics, "{}", diag).error().code == "range.statistics_field");
        // Never scored: the range report is the same whether or not the block exists.
        RP_CHECK(an::rangeTermReport(metrics, p, an::RangeGateState{}, diag)["composite"] == an::rangeTermReport(metrics, p, an::RangeGateState{})["composite"]);
    }
    RP_CHECK(!an::rangeTermReport(metrics, p, an::RangeGateState{true, "pass", ""}).contains("note") && !an::rangeTermReport(metrics, p, an::RangeGateState{true, "pass", ""}).contains("label"));
    // The chart report path: a range profile is accepted by name for reporting only; none is built yet.
    const std::string funk = readFile(funkPath);
    RP_CHECK(!funk.empty());
    auto noProfile = mg::chart::analyzeChartReport(funk, mg::chart::Dialect::Funk, JsonObject{{"profile", "range-rnb"}});
    RP_CHECK(!noProfile.ok() && noProfile.error().code == "score.unknown_profile");
    auto bad = mg::chart::analyzeChartReport(funk, mg::chart::Dialect::Funk, JsonObject{{"profile", "funk"}});
    RP_CHECK(!bad.ok() && bad.error().code == "chart.analysis.profile");
    // On real chart metrics the report reads the analysis values unchanged.
    auto base = mg::chart::analyzeChartReport(funk, mg::chart::Dialect::Funk, JsonObject{{"weights", "funk"}});
    RP_CHECK(base.ok());
    std::string real = text;
    real.replace(real.find("\"a.lo\""), 6, "\"rhythm.syncopation\"");
    auto rp = an::readRangeProfileDocument(real).value();
    Json rr = an::rangeTermReport(base.value()["metrics"], rp, an::RangeGateState{});
    RP_CHECK(rr["terms"].asArray()[3]["metric"].asString() == "rhythm.syncopation" &&
             rr["terms"].asArray()[3]["value"].asDouble() == base.value()["metrics"]["rhythm.syncopation"].asDouble());
    RP_CHECK(an::rangeProfileForDialect("funk") == "range-rnb" && an::rangeProfileForDialect("industrial") == "range-metal");
    RP_CHECK(an::rangeProfileForDialect("industrial", "v3") == "range-metal-v3" && an::rangeProfileForDialect("jazz").empty());
    return 0;
}

int guard() {
    auto p = an::readRangeProfileDocument(kProfile).value();
    RP_CHECK(an::optimisationTargetAllowed(an::weightProfileFor("funk").value()).ok());
    auto r = an::optimisationTargetAllowed(p);
    RP_CHECK(!r.ok() && r.error().code == "range.not_gated");
    auto record = [&](const std::string& sha, const std::string& verdict, const char* agreement = "not run") {
        JsonObject o{{"schema", "mg.range_gate/1"}, {"profile_sha256", sha}, {"verdict", verdict}};
        if (agreement) o["agreement"] = agreement;
        return Json(std::move(o)).dump();
    };
    // Amendment 11: the C0-C10 pass unlocks the target whatever the listening agreement, except "fail".
    RP_CHECK(an::optimisationTargetAllowedBy(p, record(p.sha256, "pass", "not run")).ok());
    RP_CHECK(an::optimisationTargetAllowedBy(p, record(p.sha256, "pass", "pass")).ok());
    RP_CHECK(an::optimisationTargetAllowedBy(p, record(p.sha256, "pass", "fail")).error().code == "range.agreement_failed");
    RP_CHECK(an::optimisationTargetAllowedBy(p, record(p.sha256, "fail", "not run")).error().code == "range.not_gated");
    RP_CHECK(an::optimisationTargetAllowedBy(p, record(p.sha256, "fail", "pass")).error().code == "range.not_gated");
    RP_CHECK(an::optimisationTargetAllowedBy(p, record(p.sha256, "pass", nullptr)).error().code == "range.not_gated");   // no agreement field
    RP_CHECK(an::optimisationTargetAllowedBy(p, record(p.sha256, "pass", "maybe")).error().code == "range.not_gated");
    RP_CHECK(an::optimisationTargetAllowedBy(p, record(std::string(64, 'a'), "pass")).error().code == "range.not_gated");
    // The label: every output from a range profile whose agreement is not "pass".
    RP_CHECK(an::rangeGateStateBy(p, record(p.sha256, "pass", "not run")).labelled());
    RP_CHECK(an::rangeGateStateBy(p, record(p.sha256, "pass", "fail")).labelled());
    RP_CHECK(!an::rangeGateStateBy(p, record(p.sha256, "pass", "pass")).labelled());
    RP_CHECK(an::rangeGateStateBy(p, std::nullopt).labelled() && !an::rangeGateStateBy(p, std::nullopt).gated);
    RP_CHECK(an::optimisationTargetAllowedBy(p, std::nullopt).error().code == "range.not_gated");
    RP_CHECK(an::optimisationTargetAllowedBy(p, std::string("not json")).error().code == "range.not_gated");

    // Amendment 14: the latest lock. Two profile documents of one name (old, new); records in lock order.
    std::string newer = kProfile;
    newer.replace(newer.find("\"bound\": 0.4"), 12, "\"bound\": 0.45");
    auto q = an::readRangeProfileDocument(newer).value();
    RP_CHECK(q.sha256 != p.sha256);
    const std::map<std::string, std::string> docs{{"analysis.profile.range-test", kProfile}, {"analysis.profile.range-test.next", newer}};
    auto rec = [&](const std::string& sha, const std::string& verdict, const std::string& agreement, const std::string& date, const char* res) {
        JsonObject o{{"profile_sha256", sha}, {"verdict", verdict}, {"agreement", agreement}, {"locked_utc", date}};
        if (res) o["profile_resource"] = res;
        return Json(std::move(o));
    };
    auto gate = [](std::vector<Json> rs) {
        Json a = Json::array();
        for (auto& r : rs) a.push(std::move(r));
        return Json(JsonObject{{"schema", "mg.range_gate/1"}, {"records", a}}).dump();
    };
    // No record, or only failing records: refused.
    RP_CHECK(an::rangeLatestLockedBy("range-test", std::nullopt, docs).error().code == "range.not_gated");
    RP_CHECK(an::rangeLatestLockedBy("range-test", gate({rec(p.sha256, "fail", "not run", "2026-12-20", nullptr)}), docs).error().code == "range.not_gated");
    // The old profile locked: it is the latest, with the not-validated label.
    const auto one = gate({rec(p.sha256, "pass", "not run", "2026-12-20", nullptr)});
    auto l1 = an::rangeLatestLockedBy("range-test", one, docs);
    RP_CHECK(l1.ok() && l1->sha256 == p.sha256 && l1->basis.find(an::kRangeUnvalidatedLabel) != std::string::npos);
    // A new profile whose gate failed does not replace it.
    auto l2 = an::rangeLatestLockedBy("range-test", gate({rec(p.sha256, "pass", "not run", "2026-12-20", nullptr),
                                                           rec(q.sha256, "fail", "not run", "2026-12-22", "analysis.profile.range-test.next")}), docs);
    RP_CHECK(l2.ok() && l2->sha256 == p.sha256);
    // Its own pass replaces it.
    auto l3 = an::rangeLatestLockedBy("range-test", gate({rec(p.sha256, "pass", "not run", "2026-12-20", nullptr),
                                                           rec(q.sha256, "pass", "pass", "2026-12-23", "analysis.profile.range-test.next")}), docs);
    RP_CHECK(l3.ok() && l3->sha256 == q.sha256 && l3->basis.find(an::kRangeUnvalidatedLabel) == std::string::npos);
    // A record naming a sha256 no embedded document has never locks.
    RP_CHECK(an::rangeLatestLockedBy("range-test", gate({rec(std::string(64, 'a'), "pass", "pass", "2026-12-20", nullptr)}), docs).error().code == "range.not_gated");
    // The latest lock failing agreement refuses again; no silent fall back to the older lock.
    RP_CHECK(an::rangeLatestLockedBy("range-test", gate({rec(p.sha256, "pass", "not run", "2026-12-20", nullptr),
                                                          rec(q.sha256, "pass", "fail", "2026-12-23", "analysis.profile.range-test.next")}), docs)
                 .error().code == "range.agreement_failed");
    // Gate state of a profile in a list is decided by its own record, with its lock date.
    auto st = an::rangeGateStateBy(p, one);
    RP_CHECK(st.gated && st.lockedUtc == "2026-12-20");
    return 0;
}

// Owner decisions 243/244: every optimisation path refuses an ungated range profile as its target with range.not_gated
// (no override); reporting-only chart analysis names the missing profile instead. suggest is checked by cli.range_guard.
int paths() {
    for (const char* name : {"range-rnb", "range-electronic", "range-rock"})
        RP_CHECK(an::weightProfileFor(name).error().code == "range.not_gated");
    // Headroom (chart_headroom.h): the profile is resolved before any input is read.
    auto headroom = mg::chart::headroomReport(JsonObject{{"weights", "range-rnb"}, {"dialect", "funk"}});
    RP_CHECK(!headroom.ok() && headroom.error().code == "range.not_gated");
    // Campaign and staged campaign validation.
    mg::evo::CampaignConfig cfg;
    mg::evo::CampaignJob job;
    job.id = "j1";
    job.request.preset = "progressive_trance";
    job.weightProfile = "range-rnb";
    cfg.jobs.push_back(job);
    auto v = mg::evo::validateCampaign(cfg);
    RP_CHECK(!v.ok() && v.error().code == "range.not_gated");
    cfg.jobs[0].weightProfile = "funk";
    RP_CHECK(mg::evo::validateCampaign(cfg).ok() || mg::evo::validateCampaign(cfg).error().code != "range.not_gated");
    mg::evo::StagedCampaignConfig staged;
    mg::evo::StagedJob sj;
    sj.id = "s1";
    sj.request.preset = "progressive_trance";
    sj.weightProfile = "range-electronic";
    staged.jobs.push_back(sj);
    staged.evolution.population = 4;
    staged.evolution.generations = 1;
    auto sv = mg::evo::validateStagedCampaign(staged);
    RP_CHECK(!sv.ok() && sv.error().code == "range.not_gated");
    // Chart analysis as used by suggest, morph and the MCP inspect tool refuses; the reporting-only entry
    // (studio chart analyze) may name a range profile: none is built, so it is an unknown profile, not a target.
    auto strict = mg::chart::analyzeChart("", mg::chart::Dialect::Funk, JsonObject{{"weights", "range-rnb"}});
    RP_CHECK(!strict.ok() && strict.error().code == "range.not_gated");
    auto report = mg::chart::analyzeChartReport("", mg::chart::Dialect::Funk, JsonObject{{"weights", "range-rnb"}});
    RP_CHECK(!report.ok() && report.error().code == "score.unknown_profile");
    return 0;
}

int resource(const std::string& manifestPath) {
    auto d = an::embeddedRangeDeclaration();
    RP_CHECK(d.ok() && d->terms.size() == 80 && d->notTerms.size() == 53);  // 45 low + 35 high; 32 excluded + 21 none
    const std::string manifest = readFile(manifestPath);
    RP_CHECK(manifest.find("\"sha256\": \"" + d->sha256 + "\"") != std::string::npos);
    Json j = Json::parse(an::embeddedResource(an::kRangeDeclarationResourceId)).value();
    RP_CHECK(j["source"]["sha256"].asString() == "205798698a477698d1dd7de9166ad575371e5f4e2993b5aee6f2fb30ea08cc62");
    RP_CHECK(j["source"]["commit"].asString() == "8dab39e11a" && j["declared_utc"].asString() == "2026-12-18T16:44:55Z");
    for (const auto& t : d->terms) RP_CHECK(t.family == an::rangeFamilyOf(t.metric) && !t.reason.empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(range_profile_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "declare" && argc > 3) {  // declare SIDES OUT: research's side file -> the declaration resource
        auto doc = an::convertSidesTable(readFile(argv[2]), "205798698a477698d1dd7de9166ad575371e5f4e2993b5aee6f2fb30ea08cc62",
                                         "docs/lab/research-review-audit/lakh-range-sides-v1.tsv", "8dab39e11a", "2026-12-18T16:44:55Z");
        if (!doc.ok()) { std::printf("range_profile_check declare: %s\n", doc.error().message.c_str()); return 1; }
        std::ofstream(argv[3], std::ios::binary) << doc.value();
        failed = 0;
    }
    if (wanted == "declaration") failed = declaration();
    if (wanted == "order") failed = order();
    if (wanted == "stats") failed = stats();
    if (wanted == "screen") failed = screen();
    if (wanted == "build") failed = build();
    if (wanted == "scoring") failed = scoring();
    if (wanted == "guard") failed = guard();
    if (wanted == "paths") failed = paths();
    if (wanted == "sources") failed = sources();
    if (wanted == "candidate") failed = candidate();
    if (wanted == "report") failed = report(argc > 2 ? argv[2] : "");
    if (wanted == "resource") failed = resource(argc > 2 ? argv[2] : "");
    if (failed == 0) std::printf("range_profile_check %s: OK\n", wanted.c_str());
    return failed;
}
