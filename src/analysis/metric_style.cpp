// MG-261 style-aware interpretation (extended by later families). Advisory, uncalibrated ranges on the
// normalized value per style and metric; they document convention, never quality, and never change values.
// Calibration against corpora is MG-273. Rationale strings cite the register where a convention is sourced.
#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/generators/song.h"

namespace mg::analysis {

namespace {
std::vector<StyleTarget> buildVoice() {
    const std::string cp = "common_practice", pr = "pop_rock", el = "electronic";
    const std::string huron = "part-writing convention (Huron 2001, register S002)";
    return {
        // MG-261 voice family
        {cp, "voice.assignment_cost", 0.0, 0.4, "efficient voice leading between successive chords (Tymoczko 2006, S014): up to about 5 semitones per change"},
        {pr, "voice.assignment_cost", 0.0, 0.5, "block-chord and riff voicings tolerate larger displacement"},
        {el, "voice.assignment_cost", 0.0, 0.6, "pads, stabs and planed chords may jump freely"},
        {cp, "voice.outer_contrary_motion", 0.3, 0.7, "outer voices favour contrary motion; " + huron},
        {pr, "voice.outer_contrary_motion", 0.1, 0.6, "bass often doubles or follows the chord root; contrary motion optional"},
        {el, "voice.outer_contrary_motion", 0.0, 0.6, "parallel planing common; no contrary-motion convention"},
        {cp, "voice.crossing_rate", 0.0, 0.05, "parts rarely cross; " + huron},
        {pr, "voice.crossing_rate", 0.0, 0.3, "melody may dip below accompaniment voicings"},
        {el, "voice.crossing_rate", 0.0, 0.5, "layered parts overlap in register by design"},
        {cp, "voice.spacing_wide_rate", 0.0, 0.1, "upper voices within an octave of each other; " + huron},
        {pr, "voice.spacing_wide_rate", 0.0, 0.5, "open voicings and melody far above the comp are common"},
        {el, "voice.spacing_wide_rate", 0.0, 0.7, "wide pads and lead/bass separation are common"},
        {cp, "voice.unresolved_tendency", 0.0, 0.2, "leading tones and chordal sevenths normally resolve; " + huron},
        {pr, "voice.unresolved_tendency", 0.0, 0.7, "leading tones often left hanging (mixolydian/ostinato practice)"},
        {el, "voice.unresolved_tendency", 0.0, 1.0, "no tendency-tone resolution convention"},
        {cp, "voice.parallel_perfect_rate", 0.0, 0.02, "parallel fifths and octaves avoided; " + huron},
        {pr, "voice.parallel_perfect_rate", 0.0, 0.6, "power chords and doubled riffs move in parallel fifths/octaves"},
        {el, "voice.parallel_perfect_rate", 0.0, 1.0, "parallel stacks and octave doubling are idiomatic"},
    };
}
std::vector<StyleTarget> buildTargets() {
    // MG-264 genre-conditioned groove targets: documented conventions, uncalibrated until MG-273; interpretation
    // only, never a groove or pleasure claim (groove responses are style dependent, Witek et al. 2014, S020).
    const std::string ho = "house", fu = "funk", ro = "rock", hh = "hiphop";
    const std::string u = "uncalibrated convention: ";
    std::vector<StyleTarget> groove = {
        {ho, "groove.kick_bass_alignment", 0.5, 1.0, u + "four-on-the-floor kick with bass locked to or answering it"},
        {fu, "groove.kick_bass_alignment", 0.3, 0.8, u + "bass interlocks with the kick, often between kicks"},
        {ro, "groove.kick_bass_alignment", 0.5, 0.95, u + "bass commonly doubles the kick pattern"},
        {hh, "groove.kick_bass_alignment", 0.4, 0.9, u + "bass follows the kick with occasional offsets"},
        {ho, "groove.complementary_coverage", 0.3, 0.8, u + "hats and percussion fill the off-beats"},
        {fu, "groove.complementary_coverage", 0.4, 0.9, u + "interlocking parts cover the sixteenth grid"},
        {ro, "groove.complementary_coverage", 0.2, 0.7, u + "parts often reinforce the same backbeat positions"},
        {hh, "groove.complementary_coverage", 0.2, 0.7, u + "sparse layers leave space"},
        {ho, "groove.accent_agreement", 0.6, 1.0, u + "parts share the downbeat/backbeat accent profile"},
        {fu, "groove.accent_agreement", 0.4, 0.8, u + "parts accent different positions (call and response)"},
        {ro, "groove.accent_agreement", 0.6, 1.0, u + "ensemble accents align on the backbeat"},
        {hh, "groove.accent_agreement", 0.5, 0.9, u + "loop-based parts mostly share accents"},
        {ho, "groove.onset_collision_density", 0.3, 0.8, u + "kick, hat and bass stack on the grid"},
        {fu, "groove.onset_collision_density", 0.1, 0.5, u + "parts avoid each other's onsets"},
        {ro, "groove.onset_collision_density", 0.3, 0.8, u + "ensemble hits together"},
        {hh, "groove.onset_collision_density", 0.2, 0.6, u + "moderate stacking around kick and snare"},
        {ho, "groove.timing_deviation", 0.0, 0.2, u + "quantized programming, offsets under about 6 ms"},
        {fu, "groove.timing_deviation", 0.05, 0.5, u + "small push/pull between players"},
        {ro, "groove.timing_deviation", 0.0, 0.4, u + "live-band spread"},
        {hh, "groove.timing_deviation", 0.1, 0.7, u + "laid-back, behind-the-beat placement"},
    };
    // MG-265 texture: thick or thin, silent or continuous, layered or constant are all stylistic choices; these
    // rows document common conventions only (uncalibrated until MG-273), never a preference for higher values.
    const std::string cp = "common_practice", pr = "pop_rock", el = "electronic";
    std::vector<StyleTarget> texture = {
        {cp, "texture.polyphony_mean", 2.0 / 7, 4.0 / 7, u + "three to five sounding pitches in chorale and keyboard textures"},
        {pr, "texture.polyphony_mean", 1.0 / 7, 4.0 / 7, u + "melody over a few chord tones; power chords are thin"},
        {el, "texture.polyphony_mean", 0.0, 5.0 / 7, u + "from a single acid line to wide stacked pads"},
        {cp, "texture.empty_beat_rate", 0.0, 0.15, u + "rests mostly at phrase ends"},
        {pr, "texture.empty_beat_rate", 0.0, 0.1, u + "continuous band texture; stops are short breaks"},
        {el, "texture.empty_beat_rate", 0.0, 0.3, u + "breakdowns and drops may leave whole bars silent"},
        {cp, "texture.sustained_overlap", 0.2, 0.8, u + "suspensions and held bass notes under moving voices"},
        {pr, "texture.sustained_overlap", 0.2, 0.9, u + "held chords under the vocal line"},
        {el, "texture.sustained_overlap", 0.0, 1.0, u + "from staccato sequences to drones"},
        {cp, "texture.active_track_variance", 0.0, 0.25, u + "ensemble parts mostly play throughout"},
        {pr, "texture.active_track_variance", 0.0, 0.3, u + "instruments drop in and out between sections"},
        {el, "texture.active_track_variance", 0.05, 0.6, u + "layer-by-layer build-ups and breakdowns"},
    };
    std::vector<StyleTarget> all = buildVoice();
    all.insert(all.end(), groove.begin(), groove.end());
    all.insert(all.end(), texture.begin(), texture.end());
    return all;
}
}  // namespace

const std::vector<StyleTarget>& styleTargets() {
    static const std::vector<StyleTarget> t = buildTargets();
    return t;
}

std::vector<std::string> styleNames() {
    std::set<std::string> s;
    for (const auto& t : styleTargets()) s.insert(t.style);
    return {s.begin(), s.end()};
}

std::optional<StyleTarget> findStyleTarget(const std::string& style, const std::string& metricId) {
    for (const auto& t : styleTargets())
        if (t.style == style && t.metricId == metricId) return t;
    return std::nullopt;
}

std::string targetFitName(TargetFit f) {
    switch (f) {
        case TargetFit::Below: return "below";
        case TargetFit::Within: return "within";
        case TargetFit::Above: return "above";
        case TargetFit::Unknown: break;
    }
    return "unknown";
}

TargetFit interpretMetric(const MetricValue& v, const std::string& style) {
    if (v.unknown) return TargetFit::Unknown;
    const MetricSpec* spec = findMetricSpec(v.id);
    if (!spec) return TargetFit::Unknown;
    double lo = spec->targetLow, hi = spec->targetHigh;
    if (auto t = findStyleTarget(style, v.id)) { lo = t->low; hi = t->high; }
    if (v.value < lo) return TargetFit::Below;
    if (v.value > hi) return TargetFit::Above;
    return TargetFit::Within;
}

std::string styleFrom(const Composition& c) {
    auto it = c.metadata.find("analysis.style");
    return it == c.metadata.end() ? std::string() : it->second;
}

// ---- MG-661 (R6-049) human-referenced style bands ----
namespace {
// BEGIN MG-661 frozen table (mirrors docs/lab/engineering/rounds/round6/style-bands-sources.json; core.r6_style_bands
// and governance.r6_style_band_sources check equality)
const char* const kFrozenSourceKeys[] = {
    "C13-R1:doi:10.1145/3769106",
    "C13-R1:arxiv:2503.16669",
    "C13-R1:doi:10.1007/s10844-013-0249-4",
    "C13-R2:arxiv:2008.01951",
    "C13-R2:ismir:2004-000240",
    "C13-R2:arxiv:2304.08953",
    "C13-R2:arxiv:2412.07948",
    "C13-R2:arxiv:2311.01616",
    "C13-R2:arxiv:2607.13903",
    "C13-R3:arxiv:1611.02796",
    "C13-R3:arxiv:2511.17879",
    "C13-R3:arxiv:2406.03460",
    "C13-R4:ismir:2011-000023",
    "C13-R4:arxiv:2406.10229",
    "C13-R4:arxiv:2610.34477",
    "C13-R4:arxiv:2311.01616",
    "C13-R4:arxiv:2606.20536",
    "C15-R1:doi:10.1080/09298215.2021.1873392",
    "C15-R1:arxiv:2010.07518",
    "C15-R1:doi:10.1109/access.2021.3065831",
    "C15-R1:doi:10.5334/tismir.357",
    "C15-R1:doi:10.2197/ipsjjip.34.998",
    "C15-R2:doi:10.1109/tmm.2022.3161851",
    "C15-R2:arxiv:2208.14345",
    "C15-R2:doi:10.30535/mto.22.1.3",
    "C15-R3:arxiv:2010.07518",
    "C15-R3:arxiv:2008.01307",
    "C15-R3:arxiv:2208.14345",
    "C15-R3:doi:10.30535/mto.22.1.3",
    "C15-R3:doi:10.5281/zenodo.1415623",
    "C15-R3:doi:10.1109/mmrp.2019.00022",
    "C15-R3:doi:10.1038/s41598-021-82629-y",
    "C15-R4:doi:10.1525/mp.2021.38.5.473",
    "C15-R4:doi:10.1038/s41598-025-16404-8",
    "C16-R1:doi:10.1145/3394171.3413671",
    "C16-R1:doi:10.1007/s00521-018-3708-6",
    "C16-R1:arxiv:2201.10936",
    "C16-R1:arxiv:2604.19532",
    "C16-R2:doi:10.1145/3394171.3413721",
    "C16-R2:arxiv:2210.06007",
    "C16-R2:arxiv:2603.01101",
    "C16-R2:doi:10.1109/waspaa.2019.8937261",
    "C16-R2:doi:10.1007/978-3-031-03789-4_12",
    "C16-R2:arxiv:2407.10462",
    "C16-R3:doi:10.3389/fdigh.2018.00025",
    "C16-R3:doi:10.1007/s00521-018-3758-9",
    "C16-R3:doi:10.1038/s42005-022-00995-z",
    "C16-R4:ismir:2004-151",
    "C16-R4:ismir:2004-165",
    "C16-R4:doi:10.1038/s42005-022-00995-z",
    "C16-R4:doi:10.3389/fdigh.2017.00020",
    "C16-R4:doi:10.3758/s13423-016-1093-7",
};
const StyleBandMapping kFrozenMapping[] = {
    {"C15-R1:doi:10.1109/access.2021.3065831", "chord tone ratio", "song.melody_chord_tone_time", false,
     "source counts melody notes whose pitch belongs to the chord sounding at their onset; the metric weights melody notes by duration"},
    {"C15-R1:doi:10.1109/access.2021.3065831", "chord tone ratio", "song.melody_strong_beat_chord_tones", false,
     "source counts all melody notes; the metric counts strong-beat melody notes only"},
    {"C15-R1:doi:10.1109/access.2021.3065831", "chord tone ratio", "harmony.chord_tone_ratio", false,
     "source counts all melody notes; the metric counts on-beat notes of every pitched track"},
    {"C15-R1:doi:10.1080/09298215.2021.1873392", "chord tone to non-chord tone ratio", "harmony.chord_tone_ratio", false,
     "source is a ratio of chord tones to non-chord tones of the melody; the metric is a share of on-beat notes of every pitched track; the quote gives no human reference value"},
    {"C15-R1:doi:10.2197/ipsjjip.34.998", "non-chord tone share (expert annotated)", "harmony.chord_tone_ratio", false,
     "source labels non-chord tones by expert functional annotation of all note events; the metric tests pitch-class membership of on-beat notes"},
    {"C15-R1:doi:10.2197/ipsjjip.34.998", "non-chord tone share (expert annotated)", "harmony.chord_tone_duration", false,
     "source counts annotated note events; the metric is the share of sounding time on chord pitch classes"},
    {"C15-R3:arxiv:2010.07518", "repeated melodic phrase coverage", "form.repeated_block_coverage", false,
     "source covers the melody by repeated phrases found by similarity-based repetition analysis; the metric covers bars of all pitched tracks by exactly repeated multi-bar blocks"},
    {"C15-R4:doi:10.1525/mp.2021.38.5.473", "crossing proportion between two streams", "voice.crossing_rate", false,
     "source measures crossing between two orchestral streams as a covariate; the metric counts voice crossings of the song; the quote gives only test statistics, no reference value"},
    {"C15-R1:doi:10.5334/tismir.357", "melodic anchoring index (MAI)", "", false,
     "no registry metric computes the melodic anchoring index"},
    {"C13-R2:arxiv:2304.08953", "structureness indicator (SI-short)", "", false,
     "no registry metric computes the fitness scape-plot structureness indicator"},
    {"C15-R3:arxiv:2008.01307", "structureness indicator (SI15)", "", false,
     "no registry metric computes the fitness scape-plot structureness indicator"},
    {"C16-R2:arxiv:2603.01101", "cross-track beat synchronisation (CBS)", "", false,
     "no registry metric computes beat-tracking based cross-track synchronisation"},
    {"C16-R4:doi:10.1038/s42005-022-00995-z", "swing ratio", "", false,
     "no registry metric computes a swing ratio"},
    {"C16-R4:ismir:2004-151", "tempo range per ballroom style", "", false,
     "tempo is a genre profile target, not a registry metric; the quote gives no range values"},
    {"C16-R4:doi:10.3389/fdigh.2017.00020", "tempo class (matras per minute)", "", false,
     "no registry metric measures matras per minute; tempo is a genre profile target"},
    {"C15-R3:arxiv:2010.07518", "share of sections exactly repeating the previous section", "", false,
     "no registry metric computes this share"},
};
// kFrozenBands: none (no quoted measure matches a registry metric definition; see style-bands.md). Entries would read
// {style, metric id, low, high, source key, measure, quoted low, quoted high, locator, quote, scale}.
const std::vector<StyleBand> kFrozenBands = {};
// END MG-661 frozen table

bool bandRowMatches(const StyleBandMapping& m, const StyleBand& b) {
    return m.sourceKey == b.sourceKey && m.measure == b.measure && m.metricId == b.metricId;
}

// Validates candidate bands against the set's source list and mapping table (fixed check order).
void acceptBands(StyleBandSet& set, const std::vector<StyleBand>& candidates) {
    for (const auto& b : candidates) {
        auto refuse = [&](const char* code, std::string msg) { set.refusals.push_back({b, code, std::move(msg)}); };
        const std::string name = "band " + b.style + "/" + b.metricId;
        if (b.sourceKey.empty() || b.measure.empty() || b.quote.empty() || b.locator.empty()) {
            refuse("style_band.missing_citation", name + ": a band needs a source key, the source's measure, a quote and a locator");
            continue;
        }
        if (std::find(set.sourceKeys.begin(), set.sourceKeys.end(), b.sourceKey) == set.sourceKeys.end()) {
            refuse("style_band.source_not_listed", name + ": source " + b.sourceKey + " is not in the frozen reference list");
            continue;
        }
        auto row = std::find_if(set.mapping.begin(), set.mapping.end(), [&](const StyleBandMapping& m) { return bandRowMatches(m, b); });
        if (row == set.mapping.end()) {
            refuse("style_band.unmapped_measure", name + ": measure '" + b.measure + "' of " + b.sourceKey + " has no mapping row to " + b.metricId);
            continue;
        }
        if (!row->definitionMatch) {
            refuse("style_band.measure_mismatch", name + ": measure '" + b.measure + "' does not match the definition of " + b.metricId + " (" + row->reason + ")");
            continue;
        }
        if (!std::isfinite(b.low) || !std::isfinite(b.high) || b.low < 0.0 || b.high > 1.0 || b.low > b.high || !findMetricSpec(b.metricId)) {
            refuse("style_band.bad_range", name + ": the band must satisfy 0 <= low <= high <= 1 on a registered metric");
            continue;
        }
        if (std::any_of(set.bands.begin(), set.bands.end(), [&](const StyleBand& x) { return x.style == b.style && x.metricId == b.metricId; })) {
            refuse("style_band.duplicate", name + ": a band for this style and metric already exists");
            continue;
        }
        set.bands.push_back(b);
    }
}

std::string str(const Json& j, const char* key) { return j[key].isString() ? j[key].asString() : std::string(); }
double num(const Json& j, const char* key, double def) { return j[key].isNumber() ? j[key].asDouble() : def; }
}  // namespace

Result<StyleBandSet> parseStyleBandSources(std::string_view json) {
    auto bad = [](std::string msg) { return Error{"style_band.bad_file", std::move(msg)}; };
    auto parsed = Json::parse(json);
    if (!parsed.ok()) return bad("the band file is not valid JSON: " + parsed.error().message);
    const Json& doc = parsed.value();
    if (!doc.isObject()) return bad("the band file is not a JSON object");
    if (str(doc, "schema") != kStyleBandSchema) return bad("the band file schema is not " + std::string(kStyleBandSchema));
    if (!doc["sources"].isArray() || !doc["mapping"].isArray() || !doc["bands"].isArray()) return bad("sources, mapping and bands must be arrays");
    StyleBandSet set;
    for (const auto& s : doc["sources"].asArray()) {
        if (!s.isObject() || str(s, "source_key").empty()) return bad("every source needs a source_key");
        set.sourceKeys.push_back(str(s, "source_key"));
    }
    for (const auto& m : doc["mapping"].asArray()) {
        if (!m.isObject()) return bad("every mapping row must be an object");
        set.mapping.push_back({str(m, "source_key"), str(m, "measure"), str(m, "metric_id"), m["definition_match"].asBool(false), str(m, "reason")});
    }
    std::vector<StyleBand> candidates;
    for (const auto& b : doc["bands"].asArray()) {
        if (!b.isObject()) return bad("every band must be an object");
        StyleBand x;
        x.style = str(b, "style");
        x.metricId = str(b, "metric_id");
        x.low = num(b, "low", std::nan(""));
        x.high = num(b, "high", std::nan(""));
        x.sourceKey = str(b, "source_key");
        x.measure = str(b, "measure");
        x.quotedLow = str(b, "quoted_low");
        x.quotedHigh = str(b, "quoted_high");
        x.locator = str(b, "locator");
        x.quote = str(b, "quote");
        x.scale = num(b, "scale", 1.0);
        candidates.push_back(std::move(x));
    }
    acceptBands(set, candidates);
    return set;
}

const StyleBandSet& builtinStyleBands() {
    static const StyleBandSet s = [] {
        StyleBandSet set;
        for (const char* k : kFrozenSourceKeys) set.sourceKeys.emplace_back(k);
        for (const auto& m : kFrozenMapping) set.mapping.push_back(m);
        acceptBands(set, kFrozenBands);
        return set;
    }();
    return s;
}

std::optional<StyleBand> findStyleBand(const StyleBandSet& set, const std::string& style, const std::string& metricId) {
    for (const auto& b : set.bands)
        if (b.style == style && b.metricId == metricId) return b;
    return std::nullopt;
}

StyleBandDiagnosis diagnoseStyleBands(const std::vector<MetricValue>& values, const std::string& style, const StyleBandSet& set) {
    StyleBandDiagnosis d;
    d.style = style;
    d.labels = {kStyleBandSoftLabel, kStyleBandLoopLabel};
    std::vector<const StyleBand*> bands;
    for (const auto& b : set.bands)
        if (b.style == style) bands.push_back(&b);
    std::sort(bands.begin(), bands.end(), [](const StyleBand* a, const StyleBand* b) { return a->metricId < b->metricId; });
    for (const StyleBand* b : bands) {
        StyleBandDiagnosisEntry e;
        e.metricId = b->metricId;
        e.low = b->low;
        e.high = b->high;
        e.sourceKey = b->sourceKey;
        e.measure = b->measure;
        e.locator = b->locator;
        auto it = std::find_if(values.begin(), values.end(), [&](const MetricValue& v) { return v.id == b->metricId; });
        if (it != values.end() && !it->unknown) {
            e.known = true;
            e.value = it->value;
            double dev = gen::rangeDeviation(it->value, b->low, b->high);
            if (dev <= 1e-9) dev = 0.0;
            e.deviation = dev;
            e.penalty = gen::softRangePenalty(dev);
            e.status = it->value < b->low && dev > 0 ? TargetFit::Below : it->value > b->high && dev > 0 ? TargetFit::Above : TargetFit::Within;
        }
        d.entries.push_back(std::move(e));
    }
    if (d.entries.empty()) d.note = "no human-referenced band for style " + (style.empty() ? std::string("(none)") : style);
    return d;
}

Json styleBandDiagnosisToJson(const StyleBandDiagnosis& d) {
    Json j = Json::object();
    j["style"] = d.style;
    j["note"] = d.note;
    Json labels = Json::array();
    for (const auto& l : d.labels) labels.push(l);
    j["labels"] = labels;
    Json es = Json::array();
    for (const auto& e : d.entries) {
        Json o = Json::object();
        o["metric_id"] = e.metricId;
        o["value"] = e.known ? Json(e.value) : Json(nullptr);
        o["low"] = e.low;
        o["high"] = e.high;
        o["status"] = targetFitName(e.status);
        o["deviation"] = e.deviation;
        o["penalty"] = e.penalty;
        o["source_key"] = e.sourceKey;
        o["measure"] = e.measure;
        o["locator"] = e.locator;
        es.push(o);
    }
    j["entries"] = es;
    return j;
}

}  // namespace mg::analysis
