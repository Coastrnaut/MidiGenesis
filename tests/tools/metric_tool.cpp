// MG-257 metric registry tool (links mg_core only, no Qt).
//   metric_tool snapshot                 print the baseline snapshot of the reference fixtures
//   metric_tool freeze <file>            write the snapshot (refuses to overwrite: baseline changes need a schema bump)
//   metric_tool write-docs <dir> [<catalog dir>]  write metric-registry.json to <dir> and metric-catalog.md to
//                                        <catalog dir> (default <dir>); the repository keeps the registry in
//                                        docs/metrics and the catalog page in tests/resources/generated/reference/metrics
//   metric_tool check <repo root>        compare snapshot with tests/fixtures/metrics/baseline_v1.txt and docs with
//                                        regenerated text; exit 1 on any difference
//   metric_tool audio-describe <wav>     MG-269: the seven audio descriptors of a 16-bit PCM WAV file, as JSON
//   metric_tool audio-render <fixture> <wav>  MG-269: write the fixture's 16-bit preview (the samples the registry describes)
//   metric_tool diversity                MG-270: batch diversity report over the reference fixtures and two variants, as JSON
//   metric_tool adherence <fixture>      MG-271: structure adherence report of a fixed request, as JSON
//   metric_tool localize <fixture> <id>  MG-272: bar / track / phrase localization of one metric, as JSON
//   metric_tool song-time <project>      MG-623: time the song family on a .mgproj (best of 5 runs, milliseconds)
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <tuple>

#include "../support/metric_reference_fixtures.h"
#include "../support/runtime_pins.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/diversity.h"
#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_catalog.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/analysis/structure_adherence.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace {
bool readFile(const std::filesystem::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::stringstream ss; ss << in.rdbuf();
    out = ss.str();
    return true;
}
bool writeFile(const std::filesystem::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary);
    out << s;
    return static_cast<bool>(out);
}
std::string lf(std::string s) {
    std::string o; o.reserve(s.size());
    for (char c : s) if (c != '\r') o += c;
    return o;
}
int usage() {
    std::fprintf(stderr, "usage: metric_tool snapshot | freeze <file> | write-docs <dir> [<catalog dir>] | check <repo root> | dump <fixture> | audio-describe <wav> | audio-render <fixture> <wav>\n");
    return 2;
}
// MG-258: notes, sections, chords and the extended (non-baseline) metric values of one reference fixture, as JSON,
// for the independent C++ oracle (tests/oracles/metric_family/, CTest oracle.metric_families; MG-843).
std::string dumpFixture(const mg::Composition& c, const std::string& name) {
    using mg::Json;
    using mg::JsonArray;
    Json root = Json::object();
    root[std::string("fixture")] = name;
    root[std::string("ticks_per_beat")] = static_cast<std::int64_t>(c.timeMap.ticksPerBeat(0));
    root[std::string("ticks_per_bar")] = static_cast<std::int64_t>(c.timeMap.ticksPerBar(0));
    Json key = Json::object();
    key[std::string("tonic")] = c.key.tonic;
    key[std::string("scale")] = c.key.scale;
    root[std::string("key")] = key;
    JsonArray tracks;
    for (const auto& t : c.tracks) {
        Json jt = Json::object();
        jt[std::string("role")] = mg::roleName(t.role);
        jt[std::string("channel")] = t.channel;  // MG-264 (additive)
        JsonArray notes;
        for (const auto& n : t.notes) {
            Json jn = Json::object();
            jn[std::string("start")] = static_cast<std::int64_t>(n.start);
            jn[std::string("duration")] = static_cast<std::int64_t>(n.duration);
            jn[std::string("pitch")] = n.pitch;
            jn[std::string("velocity")] = n.velocity;
            notes.push_back(jn);
        }
        jt[std::string("notes")] = Json(std::move(notes));
        tracks.push_back(jt);
    }
    root[std::string("tracks")] = Json(std::move(tracks));
    JsonArray sections;
    for (const auto& s : c.sections) {
        Json js = Json::object();
        js[std::string("start_tick")] = static_cast<std::int64_t>(c.timeMap.barToTick(s.startBar));
        js[std::string("end_tick")] = static_cast<std::int64_t>(c.timeMap.barToTick(s.startBar + s.bars));
        js[std::string("start_bar")] = s.startBar;  // MG-262 (additive)
        js[std::string("bars")] = s.bars;
        js[std::string("tension")] = s.tension;
        sections.push_back(js);
    }
    root[std::string("sections")] = Json(std::move(sections));
    // MG-262: meter map, key changes and PPQ so the oracle can rebuild bar windows independently (additive)
    root[std::string("ppq")] = c.timeMap.ppq();
    JsonArray meters;
    for (const auto& m : c.timeMap.meters()) {
        Json jm = Json::object();
        jm[std::string("bar")] = m.bar;
        jm[std::string("numerator")] = m.numerator;
        jm[std::string("denominator")] = m.denominator;
        meters.push_back(jm);
    }
    root[std::string("meters")] = Json(std::move(meters));
    JsonArray keys;
    for (const auto& k : c.keyChanges) {
        Json jk = Json::object();
        jk[std::string("bar")] = k.bar;
        jk[std::string("tonic")] = k.key.tonic;
        jk[std::string("scale")] = k.key.scale;
        keys.push_back(jk);
    }
    root[std::string("key_changes")] = Json(std::move(keys));
    Json meta = Json::object();  // MG-263 (additive): analysis settings such as analysis.swing
    for (const auto& [k, v] : c.metadata) meta[k] = v;
    root[std::string("metadata")] = meta;
    JsonArray tempos;  // MG-264 (additive): tempo map for millisecond timing
    for (const auto& tc : c.timeMap.tempos()) {
        Json jt = Json::object();
        jt[std::string("tick")] = static_cast<std::int64_t>(tc.tick);
        jt[std::string("micros")] = static_cast<std::int64_t>(tc.microsPerQuarter);
        tempos.push_back(jt);
    }
    root[std::string("tempos")] = Json(std::move(tempos));
    JsonArray chords;
    for (const auto& ch : c.chords) {
        Json jc = Json::object();
        jc[std::string("start")] = static_cast<std::int64_t>(ch.start);
        jc[std::string("duration")] = static_cast<std::int64_t>(ch.duration);
        jc[std::string("root")] = ch.root;
        JsonArray pcs;
        for (int p : ch.pitchClasses) pcs.push_back(Json(p));
        jc[std::string("pitch_classes")] = Json(std::move(pcs));
        chords.push_back(jc);
    }
    root[std::string("chords")] = Json(std::move(chords));
    JsonArray metrics;
    for (const auto& m : mg::analysis::computeExtendedMetrics(c)) {
        Json jm = Json::object();
        jm[std::string("id")] = m.id;
        jm[std::string("raw")] = m.raw;
        jm[std::string("value")] = m.value;
        jm[std::string("confidence")] = m.confidence;
        jm[std::string("unknown")] = m.unknown;
        metrics.push_back(jm);
    }
    root[std::string("metrics")] = Json(std::move(metrics));
    return root.dump(-1) + "\n";
}
}  // namespace

MG_TEST_MAIN_ARGS(metric_tool, int argc, char** argv) {
    using namespace mg::analysis;
    if (argc < 2) return usage();
    std::string cmd = argv[1];
    if (cmd == "snapshot" && argc == 2) {
        std::fputs(baselineSnapshot(mg::testfx::metricReferenceFixtures()).c_str(), stdout);
        return 0;
    }
    if (cmd == "dump" && argc == 3) {
        for (const auto& [name, c] : mg::testfx::metricReferenceFixtures())
            if (name == argv[2]) { std::fputs(dumpFixture(c, name).c_str(), stdout); return 0; }
        std::fprintf(stderr, "unknown fixture %s\n", argv[2]);
        return 2;
    }
    if (cmd == "audio-describe" && argc == 3) {
        std::string bytes;
        if (!readFile(argv[2], bytes)) { std::fprintf(stderr, "cannot read %s\n", argv[2]); return 2; }
        auto clip = decodePcm16Wav(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
        if (!clip.ok()) { std::fprintf(stderr, "%s: %s\n", clip.error().code.c_str(), clip.error().message.c_str()); return 2; }
        mg::Json root = mg::Json::object();
        mg::JsonArray metrics;
        for (const auto& m : computeAudioDescriptors(clip.value())) {
            mg::Json jm = mg::Json::object();
            jm[std::string("id")] = m.id;
            jm[std::string("raw")] = m.raw;
            jm[std::string("value")] = m.value;
            jm[std::string("confidence")] = m.confidence;
            jm[std::string("unknown")] = m.unknown;
            metrics.push_back(jm);
        }
        root[std::string("metrics")] = mg::Json(std::move(metrics));
        std::fputs((root.dump(-1) + "\n").c_str(), stdout);
        return 0;
    }
    if (cmd == "audio-render" && argc == 4) {
        for (const auto& [name, c] : mg::testfx::metricReferenceFixtures()) {
            if (name != argv[2]) continue;
            auto buf = mg::audio::render(c, audioPreviewOptions());
            if (!buf.ok()) { std::fprintf(stderr, "%s: %s\n", buf.error().code.c_str(), buf.error().message.c_str()); return 3; }
            auto wav = mg::audio::encodeWav16(buf.value());
            return writeFile(argv[3], std::string(wav.begin(), wav.end())) ? 0 : 2;
        }
        std::fprintf(stderr, "unknown fixture %s\n", argv[2]);
        return 2;
    }
    if (cmd == "diversity" && argc == 2) {
        // MG-270: batch = reference fixtures + c_major_song transposed +3 + c_major_song with every tick doubled;
        // references = four fixtures with provenance project:fixture:<name>.
        auto fx = mg::testfx::metricReferenceFixtures();
        std::vector<NamedComposition> batch = fx;
        mg::Composition cms;
        for (const auto& [n, c] : fx) if (n == "c_major_song") cms = c;
        auto t3 = cms, x2 = cms;
        for (auto& t : t3.tracks)
            if (t.role != mg::TrackRole::Drums && t.role != mg::TrackRole::Percussion) for (auto& n : t.notes) n.pitch += 3;
        for (auto& t : x2.tracks) for (auto& n : t.notes) { n.start *= 2; n.duration *= 2; }
        batch.push_back({"c_major_song_t3", t3});
        batch.push_back({"c_major_song_x2", x2});
        std::vector<ReferencePiece> refs;
        for (const char* r : {"c_major_song", "syncopated_expressive", "dissonant_cluster", "reference_trance"})
            for (const auto& [n, c] : fx) if (n == r) refs.push_back({n, "project:fixture:" + n, c});
        auto rep = analyzeBatchDiversity(batch, refs);
        if (!rep.ok()) { std::fprintf(stderr, "%s: %s\n", rep.error().code.c_str(), rep.error().message.c_str()); return 2; }
        const auto& r = rep.value();
        mg::Json root = mg::Json::object();
        mg::JsonArray items;
        for (std::size_t i = 0; i < r.items.size(); ++i) {
            const auto& it = r.items[i];
            mg::Json j = mg::Json::object();
            j[std::string("name")] = it.name;
            j[std::string("hasFingerprint")] = it.hasFingerprint;
            j[std::string("nearest")] = it.nearest;
            j[std::string("nearestDistance")] = it.nearestDistance;
            j[std::string("duplicateOf")] = it.duplicateOf;
            j[std::string("nearestReference")] = it.nearestReference;
            j[std::string("nearestReferenceDistance")] = it.nearestReferenceDistance;
            mg::JsonArray units;
            for (const auto& [u, occ] : invariantFingerprint(batch[i].second).units) {
                mg::JsonArray flat;
                for (const auto& s : u) { flat.push_back(mg::Json(s.interval)); flat.push_back(mg::Json(s.rhythm)); }
                units.push_back(mg::Json(std::move(flat)));
            }
            j[std::string("units")] = mg::Json(std::move(units));
            items.push_back(j);
        }
        root[std::string("items")] = mg::Json(std::move(items));
        mg::JsonArray sim;
        for (const auto& row : r.similarity) {
            mg::JsonArray jr;
            for (double v : row) jr.push_back(mg::Json(v));
            sim.push_back(mg::Json(std::move(jr)));
        }
        root[std::string("similarity")] = mg::Json(std::move(sim));
        root[std::string("duplicateRateKnown")] = r.duplicateRateKnown;
        root[std::string("duplicateRate")] = r.duplicateRate;
        root[std::string("meanNearestDistance")] = r.meanNearestDistance;
        root[std::string("coverageKnown")] = r.coverageKnown;
        root[std::string("coverage")] = r.coverage;
        mg::JsonArray covered;
        for (const auto& c : r.coveredReferences) covered.push_back(mg::Json(c));
        root[std::string("coveredReferences")] = mg::Json(std::move(covered));
        root[std::string("disclaimer")] = r.disclaimer;
        std::fputs((root.dump(-1) + "\n").c_str(), stdout);
        return 0;
    }
    if (cmd == "adherence" && argc == 3) {
        // MG-271: fixed request (per section: bars = actual, energy 0.5, bass required, pad excluded; song: lead required,
        // pitch class 1 excluded) evaluated on one reference fixture.
        for (const auto& [name, c] : mg::testfx::metricReferenceFixtures()) {
            if (name != argv[2]) continue;
            StructureRequest q;
            auto secs = c.sections;
            std::stable_sort(secs.begin(), secs.end(), [](const mg::Section& a, const mg::Section& b) { return a.startBar < b.startBar; });
            for (const auto& s : secs) {
                SectionRequest sr;
                sr.bars = s.bars;
                sr.energy = 0.5;
                sr.requiredRoles = {mg::TrackRole::Bass};
                sr.excludedRoles = {mg::TrackRole::Pad};
                q.sections.push_back(sr);
            }
            q.requiredRoles = {mg::TrackRole::Lead};
            q.excludedPitchClasses = {1};
            auto rep = evaluateStructureAdherence(q, c);
            if (!rep.ok()) { std::fprintf(stderr, "%s: %s\n", rep.error().code.c_str(), rep.error().message.c_str()); return 2; }
            mg::Json root = mg::Json::object();
            mg::JsonArray items;
            for (const auto& it : rep.value().items) {
                mg::Json j = mg::Json::object();
                j[std::string("constraint")] = it.constraint;
                j[std::string("hard")] = it.hard;
                j[std::string("satisfied")] = it.satisfied;
                j[std::string("requested")] = it.requested;
                j[std::string("actual")] = it.actual;
                mg::Json r = mg::Json::object();
                r[std::string("sectionIndex")] = it.region.sectionIndex;
                r[std::string("section")] = it.region.section;
                r[std::string("startBar")] = it.region.startBar;
                r[std::string("endBar")] = it.region.endBar;
                r[std::string("startTick")] = static_cast<std::int64_t>(it.region.startTick);
                r[std::string("endTick")] = static_cast<std::int64_t>(it.region.endTick);
                r[std::string("track")] = it.region.track;
                mg::JsonArray ids;
                for (auto id : it.region.noteIds) ids.push_back(mg::Json(static_cast<std::int64_t>(id)));
                r[std::string("noteIds")] = mg::Json(std::move(ids));
                j[std::string("region")] = r;
                items.push_back(j);
            }
            root[std::string("items")] = mg::Json(std::move(items));
            root[std::string("hardViolations")] = rep.value().hardViolations;
            root[std::string("softViolations")] = rep.value().softViolations;
            root[std::string("score")] = rep.value().score;
            std::fputs((root.dump(-1) + "\n").c_str(), stdout);
            return 0;
        }
        std::fprintf(stderr, "unknown fixture %s\n", argv[2]);
        return 2;
    }
    if (cmd == "localize" && argc == 4) {
        // MG-272: bar / track / phrase localization of one metric on one reference fixture.
        for (const auto& [name, c] : mg::testfx::metricReferenceFixtures()) {
            if (name != argv[2]) continue;
            auto loc = localizeMetric(c, argv[3]);
            if (!loc.ok()) { std::fprintf(stderr, "%s: %s\n", loc.error().code.c_str(), loc.error().message.c_str()); return 2; }
            const auto& l = loc.value();
            mg::Json root = mg::Json::object();
            root[std::string("metric")] = l.metricId;
            mg::Json g = mg::Json::object();
            g[std::string("value")] = l.global.value;
            g[std::string("raw")] = l.global.raw;
            g[std::string("unknown")] = l.global.unknown;
            root[std::string("global")] = g;
            mg::JsonArray slices;
            for (const auto& s : l.slices) {
                mg::Json j = mg::Json::object();
                j[std::string("kind")] = sliceKindName(s.kind);
                j[std::string("index")] = s.index;
                j[std::string("startBar")] = s.startBar;
                j[std::string("endBar")] = s.endBar;
                j[std::string("startTick")] = static_cast<std::int64_t>(s.startTick);
                j[std::string("endTick")] = static_cast<std::int64_t>(s.endTick);
                j[std::string("track")] = s.track;
                j[std::string("unknown")] = s.unknown;
                j[std::string("value")] = s.value;
                j[std::string("raw")] = s.raw;
                j[std::string("deviation")] = s.deviation;
                j[std::string("noteCount")] = static_cast<std::int64_t>(s.noteIds.size());
                slices.push_back(j);
            }
            root[std::string("slices")] = mg::Json(std::move(slices));
            mg::JsonArray flagged;
            for (const auto& f : l.flagged) {
                mg::Json j = mg::Json::object();
                j[std::string("slice")] = static_cast<std::int64_t>(f.slice);
                j[std::string("confidence")] = f.confidence;
                j[std::string("suggestion")] = f.suggestion;
                flagged.push_back(j);
            }
            root[std::string("flagged")] = mg::Json(std::move(flagged));
            std::fputs((root.dump(-1) + "\n").c_str(), stdout);
            return 0;
        }
        std::fprintf(stderr, "unknown fixture %s\n", argv[2]);
        return 2;
    }
    if (cmd == "calibrate" && argc == 2) {
        auto p = calibrateMetrics(syntheticCalibrationSet());
        if (!p.ok()) { std::fprintf(stderr, "%s: %s\n", p.error().code.c_str(), p.error().message.c_str()); return 1; }
        std::fputs(calibrationReportJson(p.value()).c_str(), stdout);
        return 0;
    }
    if (cmd == "rank-synthetic" && argc == 2) {
        const auto cands = syntheticRankingCandidates();
        mg::JsonArray policies;
        for (auto pol : {UnknownPolicy::Incomparable, UnknownPolicy::Pessimistic}) {
            RankingOptions o;
            o.objectives = syntheticRankingObjectives();
            o.unknownPolicy = pol;
            auto r = rankCandidates(cands, o);
            if (!r.ok()) { std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str()); return 1; }
            std::vector<const RankedCandidate*> byIndex(cands.size());
            for (const auto& c : r.value().ranked) byIndex[c.index] = &c;
            mg::Json p = mg::Json::object();
            p[std::string("policy")] = unknownPolicyName(pol);
            mg::JsonArray cs;
            for (const auto* c : byIndex) {
                mg::Json j = mg::Json::object();
                j[std::string("id")] = c->id;
                mg::JsonArray vals;
                for (const auto& v : c->objectiveValues) vals.push_back(v ? mg::Json(*v) : mg::Json());
                j[std::string("values")] = mg::Json(std::move(vals));
                j[std::string("front")] = c->front;
                j[std::string("dominated_by")] = static_cast<std::int64_t>(c->dominatedBy);
                cs.push_back(j);
            }
            p[std::string("candidates")] = mg::Json(std::move(cs));
            mg::JsonArray fronts;
            for (const auto& f : r.value().fronts) {
                mg::JsonArray a;
                for (auto i : f) a.push_back(mg::Json(static_cast<std::int64_t>(i)));
                fronts.push_back(mg::Json(std::move(a)));
            }
            p[std::string("fronts")] = mg::Json(std::move(fronts));
            policies.push_back(p);
        }
        mg::Json root = mg::Json::object();
        root[std::string("policies")] = mg::Json(std::move(policies));
        std::fputs((root.dump(-1) + "\n").c_str(), stdout);
        return 0;
    }
    if (cmd == "catalog-check" && argc == 3) {
        const std::filesystem::path root = argv[2];
        const auto s = metricCatalogSummary();
        std::string corpus;  // every file under tests/ except tests/fixtures/
        std::error_code ec;
        for (auto it = std::filesystem::recursive_directory_iterator(root / "tests", ec); !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
            if (it->is_directory() && it->path().filename() == "fixtures") { it.disable_recursion_pending(); continue; }
            std::string text;
            if (it->is_regular_file() && readFile(it->path(), text)) corpus += text;
        }
        // the frozen baseline snapshot under tests/fixtures is the regression oracle of the 39 baseline metrics (core.metric_baseline)
        std::string frozen;
        readFile(root / "tests" / "fixtures" / "metrics" / "baseline_v1.txt", frozen);
        std::vector<std::string> untested, frozenOnly;
        for (const auto& m : metricRegistry()) {
            if (corpus.find(m.id) != std::string::npos) continue;
            if (frozen.find("id=" + m.id + " ") != std::string::npos) frozenOnly.push_back(m.id); else untested.push_back(m.id);
        }
        for (const auto& id : frozenOnly) std::printf("frozen-baseline-only: %s (named only by the frozen baseline oracle)\n", id.c_str());
        for (const auto& p : s.incomplete) std::fprintf(stderr, "field: %s\n", p.c_str());
        for (const auto& id : untested) std::fprintf(stderr, "untested: %s not named in tests/\n", id.c_str());
        if (s.distinctAfterDedup < kMetricCatalogTarget) std::fprintf(stderr, "target: distinct after dedup %zu < %zu\n", s.distinctAfterDedup, kMetricCatalogTarget);
        for (const auto& g : s.mergedClusters) {
            std::string line;
            for (const auto& id : g) line += (line.empty() ? "" : ", ") + id;
            std::printf("merged: %s\n", line.c_str());
        }
        std::printf("metric_tool catalog-check: %zu registered, %zu unique, %zu distinct after dedup (target %zu), %zu field gaps, %zu ids not named in tests/ (%zu covered only by the frozen baseline oracle)\n",
                    s.registered, s.uniqueIds, s.distinctAfterDedup, kMetricCatalogTarget, s.incomplete.size(), untested.size(), frozenOnly.size());
        return (s.meetsTarget && untested.empty()) ? 0 : 1;
    }
    if (cmd == "freeze" && argc == 3) {
        std::filesystem::path p = argv[2];
        if (std::filesystem::exists(p)) {
            std::fprintf(stderr, "refusing to overwrite frozen baseline %s (baseline changes require a schema bump)\n", argv[2]);
            return 3;
        }
        return writeFile(p, baselineSnapshot(mg::testfx::metricReferenceFixtures())) ? 0 : 2;
    }
    if (cmd == "song-time" && argc == 3) {  // MG-623 NFR-002
        auto c = mg::loadProject(argv[2]);
        if (!c) { std::fprintf(stderr, "cannot load %s: %s\n", argv[2], c.error().message.c_str()); return 2; }
        std::size_t notes = 0;
        for (const auto& t : c.value().tracks) notes += t.notes.size();
        double best = 1e18;
        std::size_t n = 0;
        for (int i = 0; i < 5; ++i) {
            const auto t0 = std::chrono::steady_clock::now();
            n = computeSongDescriptors(c.value()).size();
            best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
        }
        std::printf("song-time: %zu metrics, %d bars, %zu notes, best of 5: %.2f ms\n", n, c.value().totalBars(), notes, best);
        return 0;
    }
    if (cmd == "write-docs" && (argc == 3 || argc == 4)) {
        std::filesystem::path d = argv[2];
        std::filesystem::path catalogDir = argc == 4 ? std::filesystem::path(argv[3]) : d;
        bool ok = writeFile(catalogDir / "metric-catalog.md", registryMarkdown()) && writeFile(d / "metric-registry.json", registryJson());
        std::printf("wrote %s (%zu metrics, schema %s)\n", d.string().c_str(), metricCount(), kMetricSchemaVersion);
        return ok ? 0 : 2;
    }
    if (cmd == "check" && argc == 3) {
        std::filesystem::path root = argv[2];
        int failures = 0;
        std::string frozen;
        // Chore C48-2: a math runtime with a runtime pin set (tests/fixtures/runtime-pins/<label>, recorded on that runtime)
        // compares exactly against the set's metrics/baseline_v1.txt; core.r7_stats_runtime_pins checks that every
        // decision there equals the frozen Windows baseline. Everywhere else the frozen baseline below, byte for byte.
        std::filesystem::path baseline = root / "tests" / "fixtures" / "metrics" / "baseline_v1.txt";
        const auto set = mg::testfx::runtimePinSetFor(root, mg::platform::mathRuntime());
        if (!set.empty() && std::filesystem::is_regular_file(set / "metrics" / "baseline_v1.txt")) {
            baseline = set / "metrics" / "baseline_v1.txt";
            std::printf("math runtime %s: runtime pin set %s (chore C48-2)\n", mg::platform::mathRuntime().c_str(), set.filename().string().c_str());
        }
        if (!readFile(baseline, frozen)) { std::fprintf(stderr, "missing frozen baseline\n"); return 2; }
        for (const auto& d : diffSnapshots(frozen, baselineSnapshot(mg::testfx::metricReferenceFixtures()))) { std::fprintf(stderr, "baseline: %s\n", d.c_str()); ++failures; }
        // The registry export stays in docs/metrics; the generated catalog page lives in the lab reference (RP-186).
        const std::tuple<const char*, const char*, std::string> docs[] = {
            {"tests/resources/generated/reference/metrics", "metric-catalog.md", registryMarkdown()}, {"docs/metrics", "metric-registry.json", registryJson()}};
        for (const auto& [dir, name, expect] : docs) {
            std::string have;
            if (!readFile(root / dir / name, have)) { std::fprintf(stderr, "docs: missing %s/%s\n", dir, name); ++failures; continue; }
            if (lf(have) != lf(expect)) {
                std::fprintf(stderr, "docs: %s/%s is stale; run metric_tool write-docs docs/metrics tests/resources/generated/reference/metrics\n", dir, name);
                ++failures;
            }
        }
        if (failures) { std::fprintf(stderr, "metric_tool check: %d difference(s)\n", failures); return 1; }
        std::printf("metric_tool check: OK (%zu baseline metrics x 7 fixtures byte-identical; %zu metrics registered; schema %s)\n",
                    kBaselineMetricCount, metricCount(), kMetricSchemaVersion);
        return 0;
    }
    return usage();
}
