// MG-661 (R6-049) Qt-free check core.r6_style_bands: the frozen reference file equals the built-in band table
// (source keys, mapping rows, bands); a band is accepted only with a full citation, a listed source and a mapping row
// whose definition matches; the six planted defects are refused with their codes in the fixed order; a malformed file
// fails as a whole; lookups find only accepted bands; the diagnosis reports status, relative distance, soft penalty,
// citation, unknown values and both labels.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"

namespace {
using namespace mg;
using namespace mg::analysis;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

void frozenEqualsBuiltin() {
    const std::string path = std::string(MG_DOCS_DIR) + "/lab/engineering/rounds/round6/style-bands-sources.json";
    const std::string text = readFile(path);
    check(!text.empty(), "frozen file readable: " + path);
    auto r = parseStyleBandSources(text);
    check(r.ok(), "frozen file parses");
    if (!r.ok()) return;
    const StyleBandSet& f = r.value();
    const StyleBandSet& b = builtinStyleBands();
    check(f.refusals.empty(), "frozen file has no refused band");
    check(f.sourceKeys == b.sourceKeys, "built-in source keys equal the frozen file");
    check(f.sourceKeys.size() == 52, "52 listed sources");
    check(f.mapping.size() == b.mapping.size(), "built-in mapping row count equals the frozen file");
    for (std::size_t i = 0; i < f.mapping.size() && i < b.mapping.size(); ++i) {
        const auto& x = f.mapping[i];
        const auto& y = b.mapping[i];
        check(x.sourceKey == y.sourceKey && x.measure == y.measure && x.metricId == y.metricId && x.definitionMatch == y.definitionMatch &&
                  x.reason == y.reason,
              "mapping row " + std::to_string(i) + " equal");
        check(!x.metricId.empty() ? findMetricSpec(x.metricId) != nullptr : true, "mapping metric registered: " + x.metricId);
    }
    check(f.bands.size() == b.bands.size(), "built-in band count equals the frozen file");
    for (std::size_t i = 0; i < f.bands.size() && i < b.bands.size(); ++i)
        check(f.bands[i].style == b.bands[i].style && f.bands[i].metricId == b.bands[i].metricId && near(f.bands[i].low, b.bands[i].low) &&
                  near(f.bands[i].high, b.bands[i].high) && f.bands[i].sourceKey == b.bands[i].sourceKey,
              "band " + std::to_string(i) + " equal");
    // US1 sc1: every accepted built-in band carries a full citation and a matching mapping row
    for (const auto& band : b.bands) {
        check(!band.sourceKey.empty() && !band.measure.empty() && !band.quote.empty() && !band.locator.empty(), "built-in band cited");
        bool mapped = false;
        for (const auto& m : b.mapping) mapped = mapped || (m.sourceKey == band.sourceKey && m.measure == band.measure && m.metricId == band.metricId && m.definitionMatch);
        check(mapped, "built-in band mapped with matching definition");
    }
}

void plantedRefusals() {
    const std::string text = readFile(std::string(MG_FIXTURE_DIR) + "/r6_style_bands/planted_bands.json");
    auto r = parseStyleBandSources(text);
    check(r.ok(), "planted file parses");
    if (!r.ok()) return;
    const StyleBandSet& s = r.value();
    check(s.bands.size() == 1, "exactly one planted band accepted");
    if (!s.bands.empty()) {
        const auto& b = s.bands.front();
        check(b.style == "pop_rock" && b.metricId == "harmony.chord_tone_ratio" && near(b.low, 0.6) && near(b.high, 0.8), "valid planted band values");
        check(b.sourceKey == "PLANTED-1:test:planted-a" && b.measure == "planted chord-tone share" && !b.quote.empty() && b.locator == "planted table 1",
              "valid planted band citation");
    }
    const std::vector<std::string> want = {"style_band.source_not_listed", "style_band.unmapped_measure", "style_band.measure_mismatch",
                                           "style_band.missing_citation", "style_band.bad_range", "style_band.duplicate"};
    check(s.refusals.size() == want.size(), "six planted refusals");
    for (std::size_t i = 0; i < want.size() && i < s.refusals.size(); ++i)
        check(s.refusals[i].code == want[i], "refusal " + std::to_string(i) + " is " + want[i] + " (got " + s.refusals[i].code + ")");
    for (const auto& rf : s.refusals) check(!rf.message.empty(), "refusal message present");
    // lookups: only the accepted band
    check(findStyleBand(s, "pop_rock", "harmony.chord_tone_ratio").has_value(), "lookup finds the accepted band");
    check(near(findStyleBand(s, "pop_rock", "harmony.chord_tone_ratio")->low, 0.6), "lookup returns the first band, not the duplicate");
    check(!findStyleBand(s, "electronic", "harmony.chord_tone_ratio").has_value(), "refused bands are not found");
    check(!findStyleBand(s, "electronic", "song.melody_chord_tone_time").has_value(), "mismatched band not found");
    check(!findStyleBand(s, "common_practice", "harmony.chord_tone_ratio").has_value(), "bad range band not found");
}

void orderAndEdgeCases() {
    // citation is checked first: an empty source key is a missing citation, not an unlisted source
    const std::string base = readFile(std::string(MG_FIXTURE_DIR) + "/r6_style_bands/planted_bands.json");
    auto j = Json::parse(base);
    check(j.ok(), "planted json parses");
    if (!j.ok()) return;
    Json doc = j.value();
    JsonArray bands;
    Json b = doc["bands"].asArray().front();
    b["source_key"] = Json("");
    bands.push_back(b);
    Json c = doc["bands"].asArray().front();
    c["high"] = Json(1.5);
    c["style"] = Json("electronic");
    bands.push_back(c);
    Json d = doc["bands"].asArray().front();
    d["metric_id"] = Json("no.such_metric");
    d["style"] = Json("house");
    bands.push_back(d);
    doc["bands"] = Json(bands);
    auto r = parseStyleBandSources(doc.dump());
    check(r.ok(), "edited planted file parses");
    if (!r.ok()) return;
    check(r.value().bands.empty(), "no edited band accepted");
    check(r.value().refusals.size() == 3, "three edited refusals");
    if (r.value().refusals.size() == 3) {
        check(r.value().refusals[0].code == "style_band.missing_citation", "empty source key -> missing_citation");
        check(r.value().refusals[1].code == "style_band.bad_range", "high above 1 -> bad_range");
        check(r.value().refusals[2].code == "style_band.unmapped_measure", "unregistered metric has no mapping row -> unmapped_measure");
    }
    // malformed files fail as a whole (US1 sc9)
    auto m = parseStyleBandSources(readFile(std::string(MG_FIXTURE_DIR) + "/r6_style_bands/malformed.json"));
    check(!m.ok() && m.error().code == "style_band.bad_file", "wrong schema -> style_band.bad_file");
    auto g = parseStyleBandSources("{ not json");
    check(!g.ok() && g.error().code == "style_band.bad_file", "invalid json -> style_band.bad_file");
    auto n = parseStyleBandSources(R"({"schema":"mg.style_bands_sources.v1","sources":[],"mapping":[]})");
    check(!n.ok() && n.error().code == "style_band.bad_file", "missing bands array -> style_band.bad_file");
}

MetricValue mv(const std::string& id, double v, bool unknown = false) {
    MetricValue m;
    m.id = id;
    m.value = v;
    m.raw = v;
    m.unknown = unknown;
    return m;
}

void diagnosis() {
    auto r = parseStyleBandSources(readFile(std::string(MG_FIXTURE_DIR) + "/r6_style_bands/planted_bands.json"));
    if (!r.ok()) { check(false, "planted parse for diagnosis"); return; }
    const StyleBandSet& s = r.value();
    auto entry = [&](double v, bool unknown) {
        return diagnoseStyleBands({mv("harmony.chord_tone_ratio", v, unknown)}, "pop_rock", s);
    };
    const auto in = entry(0.7, false);
    check(in.entries.size() == 1, "one entry for the pop_rock band");
    if (in.entries.size() == 1) {
        const auto& e = in.entries[0];
        check(e.known && e.status == TargetFit::Within && near(e.deviation, 0) && near(e.penalty, 0), "inside: within, 0, 0");
        check(e.sourceKey == "PLANTED-1:test:planted-a" && e.measure == "planted chord-tone share" && e.locator == "planted table 1", "entry citation");
    }
    const auto lo = entry(0.45, false);
    if (lo.entries.size() == 1) {
        const auto& e = lo.entries[0];
        check(e.status == TargetFit::Below, "below");
        check(near(e.deviation, (0.6 - 0.45) / 0.6), "relative deviation below");
        check(near(e.penalty, std::min(1.0, e.deviation / 0.25)), "soft penalty below");
    } else check(false, "below entry");
    const auto hi = entry(0.84, false);
    if (hi.entries.size() == 1) {
        const auto& e = hi.entries[0];
        check(e.status == TargetFit::Above && near(e.deviation, (0.84 - 0.8) / 0.8) && near(e.penalty, e.deviation / 0.25), "above, deviation, penalty < 1");
        check(e.penalty < 1.0, "slightly above is a partial penalty");
    } else check(false, "above entry");
    const auto unk = entry(0.0, true);
    if (unk.entries.size() == 1) check(!unk.entries[0].known && unk.entries[0].status == TargetFit::Unknown && near(unk.entries[0].deviation, 0), "unknown value stays unknown");
    else check(false, "unknown entry");
    const auto missing = diagnoseStyleBands({}, "pop_rock", s);
    check(missing.entries.size() == 1 && missing.entries[0].status == TargetFit::Unknown, "missing metric value -> unknown");
    const auto none = diagnoseStyleBands({mv("harmony.chord_tone_ratio", 0.7)}, "electronic", s);
    check(none.entries.empty() && !none.note.empty(), "style without accepted band: no entries, note");
    const auto builtin = diagnoseStyleBands({mv("harmony.chord_tone_ratio", 0.7)}, "pop_rock", builtinStyleBands());
    check(builtin.entries.empty() && !builtin.note.empty(), "built-in set has no pop_rock band; nothing invented");
    for (const auto* d : {&in, &none}) {
        bool soft = false, loop = false;
        for (const auto& l : d->labels) {
            soft = soft || l == kStyleBandSoftLabel;
            loop = loop || l == kStyleBandLoopLabel;
        }
        check(soft && loop, "both labels present");
    }
    const Json js = styleBandDiagnosisToJson(lo);
    check(js["style"].asString() == "pop_rock" && js["entries"].size() == 1 && js["labels"].size() == 2, "diagnosis json shape");
    check(js["entries"].asArray()[0]["status"].asString() == "below" && js["entries"].asArray()[0]["source_key"].asString() == "PLANTED-1:test:planted-a",
          "diagnosis json entry");
    check(std::string(kStyleBandSoftLabel) == "soft reference, not quality" && std::string(kStyleBandLoopLabel) == "loop-vs-form discrimination: unvalidated",
          "label texts");
}
}  // namespace

MG_TEST_MAIN(r6_style_bands_check) {
    frozenEqualsBuiltin();
    plantedRefusals();
    orderAndEdgeCases();
    diagnosis();
    if (failures) {
        std::printf("r6_style_bands_check: %d failures\n", failures);
        return 1;
    }
    std::printf("r6_style_bands_check: OK\n");
    return 0;
}
