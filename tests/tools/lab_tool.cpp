// MG-255 discovery lab tool (Qt-free, links mg_core only; no network, no process launch, no code loading).
//   lab_tool run BRIEF.json [--out-dir DIR]   run one research cycle, write report.json + report.md
//   lab_tool promote ROOT                     rebuild tests/fixtures/lab/promoted.json from every cycle's review
//   lab_tool check ROOT                       CTest catalog.discovery_lab: reproduce every committed cycle exactly
//   lab_tool selftest                         CTest catalog.discovery_lab_negative: negative table + independent oracle
//   lab_tool shortlist-classes [--threshold X] CTest catalog.lab_shortlist_classes(_planted): per-class keep/drop (MG-1232)
//   lab_tool no-effect ROOT                   CTest catalog.lab_no_effect: sampled values with no effect (MG-1261)
//   lab_tool seed-sensitive ROOT              CTest catalog.lab_seed_sensitive: seed sensitivity (MG-1262)
//   lab_tool raw-semitones ROOT               CTest catalog.lab_raw_semitones: raw semitones beside the band (MG-1265)
//   lab_tool band-scope ROOT                  CTest catalog.lab_band_scope: whole-piece band scope warning (MG-1272)
//   lab_tool role-guard ROOT                  CTest backlog.cap_0510b.ac01_role_guarded_diverse_shortlist (MG-2132)
//   lab_tool seed-duplicates ROOT             CTest backlog.cap_0512.ac02_skip_duplicate_fingerprint_lab_candi (MG-2138)
//   lab_tool band-warning                     CTest backlog.cap_0512.ac03_warn_when_band_do_not_separate_candi (MG-2138)
//   lab_tool ship-guard ROOT                  CTest backlog.cap_0319.ac01_ship_promoted_lab_preset_after_owner (MG-1820)
//   lab_tool factor-warning                   CTest backlog.cap_0512.ac04_warn_when_hypothesis_factor_not_vari (MG-2138)
// Exit 0 ok, 1 check failure, 2 usage, 3 I/O.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/generators/discovery_lab.h"
#include "midigenesis/generators/semantic_diversity.h"

using namespace mg;
using namespace mg::gen;
namespace fsys = std::filesystem;

namespace {
std::optional<std::string> readFile(const fsys::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    std::stringstream ss;
    ss << f.rdbuf();
    std::string s = ss.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());  // CRLF tolerant
    return s;
}
bool writeFile(const fsys::path& p, const std::string& s) {
    std::ofstream f(p, std::ios::binary);
    if (!f) return false;
    f << s;
    return static_cast<bool>(f);
}
std::string reportText(const LabReport& r) { return labReportJson(r).dump(1) + "\n"; }

std::vector<fsys::path> cycleDirs(const fsys::path& root) {
    std::vector<fsys::path> out;
    std::error_code ec;
    const fsys::path dir = root / "tests" / "fixtures" / "lab" / "cycles";
    for (const auto& e : fsys::directory_iterator(dir, ec))
        if (e.is_directory() && fsys::exists(e.path() / "brief.json")) out.push_back(e.path());
    std::sort(out.begin(), out.end());
    return out;
}

Result<LabBrief> loadBrief(const fsys::path& p) {
    auto text = readFile(p);
    if (!text) return Result<LabBrief>::fail("io.read", "cannot read " + p.string());
    return parseLabBriefText(*text);
}
Result<LabReview> loadReview(const fsys::path& p) {
    auto text = readFile(p);
    if (!text) return Result<LabReview>::fail("io.read", "cannot read " + p.string());
    auto j = Json::parse(*text);
    if (!j) return Result<LabReview>::fail("lab.bad_json", j.error().message);
    return parseLabReview(j.value());
}

int cmdRun(int argc, char** argv) {
    if (argc < 3) return 2;
    fsys::path brief = pathFromUtf8(argv[2]);
    fsys::path out = brief.parent_path();
    for (int i = 3; i + 1 < argc; ++i)
        if (std::string(argv[i]) == "--out-dir") out = pathFromUtf8(argv[i + 1]);
    auto b = loadBrief(brief);
    if (!b) { std::fprintf(stderr, "error: [%s] %s\n", b.error().code.c_str(), b.error().message.c_str()); return 1; }
    auto r = runLabCycle(b.value());
    if (!r) { std::fprintf(stderr, "error: [%s] %s\n", r.error().code.c_str(), r.error().message.c_str()); return 1; }
    std::error_code ec;
    fsys::create_directories(out, ec);
    if (!writeFile(out / "report.json", reportText(r.value())) || !writeFile(out / "report.md", labReportMarkdown(r.value()))) return 3;
    const auto& rep = r.value();
    std::printf("cycle %s: evaluated=%zu valid=%zu refused=%zu invalid=%zu unstable=%zu successful=%s shortlist=%zu\n", rep.brief.c_str(), rep.evaluated,
                rep.valid, rep.refused, rep.invalid, rep.unstable, rep.successful ? "yes" : "no", rep.shortlist.size());
    return 0;
}

// Rebuilds promotions from every cycle's report and review (reports are recomputed, never read back).
Result<std::vector<PromotedPreset>> allPromotions(const fsys::path& root, std::size_t* cycles, std::size_t* successful, std::vector<std::string>* problems) {
    std::vector<PromotedPreset> all;
    for (const auto& dir : cycleDirs(root)) {
        ++*cycles;
        auto b = loadBrief(dir / "brief.json");
        if (!b) { problems->push_back(dir.filename().string() + ": brief: [" + b.error().code + "] " + b.error().message); continue; }
        auto r = runLabCycle(b.value());
        if (!r) { problems->push_back(dir.filename().string() + ": run: [" + r.error().code + "] " + r.error().message); continue; }
        if (r.value().successful) ++*successful;
        // Shortlist diversity, recomputed independently from the reported provenance (MG-253 descriptor).
        {
            const auto& reg = GeneratorRegistry::builtin();
            const Context ctx = catalogFixtureContext();
            std::vector<std::pair<std::string, SemanticDescriptor>> d;
            for (const auto& id : r.value().shortlist) {
                const LabCandidate* c = r.value().candidate(id);
                auto info = c ? reg.info(c->strategy) : Result<StrategyInfo>::fail("x", "x");
                auto out = info ? reg.run(c->strategy, labCandidateInput(info.value(), c->role, r.value().bars, c->params), RandomStream(c->seed))
                                : Result<std::vector<Note>>::fail("x", "x");
                if (!out || catalogFingerprint(out.value()) != c->fingerprint) { problems->push_back(dir.filename().string() + ": shortlisted " + id + " does not reproduce"); continue; }
                d.emplace_back(id, semanticDescriptor(out.value(), ctx));
            }
            for (std::size_t i = 0; i < d.size(); ++i)
                for (std::size_t j = i + 1; j < d.size(); ++j)
                    if (semanticDistance(d[i].second, d[j].second) < kNearDuplicateDistance)
                        problems->push_back(dir.filename().string() + ": shortlisted " + d[i].first + " and " + d[j].first + " are near-duplicates");
        }
        auto json = readFile(dir / "report.json");
        auto md = readFile(dir / "report.md");
        if (!json || *json != reportText(r.value())) problems->push_back(dir.filename().string() + ": report.json not reproduced");
        if (!md || *md != labReportMarkdown(r.value())) problems->push_back(dir.filename().string() + ": report.md not reproduced");
        if (!fsys::exists(dir / "review.json")) continue;
        auto rv = loadReview(dir / "review.json");
        if (!rv) { problems->push_back(dir.filename().string() + ": review: [" + rv.error().code + "] " + rv.error().message); continue; }
        auto pr = promoteCandidates(r.value(), rv.value());
        if (!pr) { problems->push_back(dir.filename().string() + ": promotion: [" + pr.error().code + "] " + pr.error().message); continue; }
        all.insert(all.end(), pr.value().begin(), pr.value().end());
    }
    return all;
}

int cmdPromote(int argc, char** argv) {
    if (argc != 3) return 2;
    const fsys::path root = pathFromUtf8(argv[2]);
    std::size_t cycles = 0, successful = 0;
    std::vector<std::string> problems;
    auto all = allPromotions(root, &cycles, &successful, &problems);
    for (const auto& p : problems) std::fprintf(stderr, "%s\n", p.c_str());
    if (!problems.empty()) { std::fprintf(stderr, "promote: %zu problems (write reports with `lab_tool run` first)\n", problems.size()); return 1; }
    if (!writeFile(root / "tests" / "fixtures" / "lab" / "promoted.json", promotedJson(all.value()).dump(1) + "\n")) return 3;
    std::printf("promote: %zu cycles, %zu presets written\n", cycles, all.value().size());
    return 0;
}

int cmdCheck(int argc, char** argv) {
    if (argc != 3) return 2;
    const auto t0 = std::chrono::steady_clock::now();
    const fsys::path root = pathFromUtf8(argv[2]);
    const auto& reg = GeneratorRegistry::builtin();
    const std::size_t strategiesBefore = reg.size();
    std::size_t cycles = 0, successful = 0;
    std::vector<std::string> problems;
    auto all = allPromotions(root, &cycles, &successful, &problems);

    // Isolation: promoted presets are data in tests/fixtures/lab/promoted.json; it must equal the recomputed promotions.
    auto committed = readFile(root / "tests" / "fixtures" / "lab" / "promoted.json");
    if (!committed) problems.push_back("tests/fixtures/lab/promoted.json missing");
    else {
        auto j = Json::parse(*committed);
        auto parsed = j ? parsePromoted(j.value()) : Result<std::vector<PromotedPreset>>(j.error());
        if (!parsed) problems.push_back("promoted.json: [" + parsed.error().code + "] " + parsed.error().message);
        else if (promotedJson(parsed.value()).dump(1) != promotedJson(all.value()).dump(1)) problems.push_back("promoted.json differs from the promotions recomputed from reviews");
    }
    std::size_t reproduced = 0;
    for (const auto& p : all.value()) {
        auto st = reproducePreset(p);
        if (!st) problems.push_back("preset " + p.candidate + ": [" + st.error().code + "] " + st.error().message);
        else ++reproduced;
    }
    // The lab never changes the catalog: same strategy count, and committed catalog fixtures of promoted strategies hold.
    if (reg.size() != strategiesBefore) problems.push_back("registry size changed during the lab run");
    if (auto fx = readFile(root / "tests" / "catalog" / "fixtures.json")) {
        auto j = Json::parse(*fx);
        if (!j) problems.push_back("tests/catalog/fixtures.json unreadable");
        else
            for (const auto& p : all.value()) {
                auto info = reg.info(p.strategy);
                if (!info) { problems.push_back("unknown promoted strategy " + p.strategy); continue; }
                auto out = reg.run(p.strategy, catalogFixtureInput(info.value()), RandomStream(kCatalogFixtureSeed));
                if (!out || catalogFingerprint(out.value()) != j.value()["fixtures"][p.strategy]["sha256"].asString())
                    problems.push_back("catalog fixture of " + p.strategy + " changed");
            }
    } else problems.push_back("tests/catalog/fixtures.json missing");

    if (successful < 5) problems.push_back("only " + std::to_string(successful) + " successful cycles (need >= 5)");
    for (const auto& p : problems) std::fprintf(stderr, "FAIL %s\n", p.c_str());
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("lab check: %zu cycles reproduced, %zu successful, %zu promoted presets reproduced, %zu problems, wall_s=%.1f\n",
                problems.empty() ? cycles : 0, successful, reproduced, problems.size(), secs);
    return problems.empty() ? 0 : 1;
}

// ---------------- selftest ----------------
const char* kHead = R"("schema":"midigenesis.lab.brief","version":1,"id":"t","question":"q","hypothesis":"h","author":"selftest",)";
std::string brief(const std::string& rest) { return std::string("{") + kHead + rest + "}"; }
const char* kTargets = R"("targets":[{"metric":"pitch.range_semitones","low":0.1,"high":0.6}],)";
const char* kSpace = R"("space":{"strategies":["contour_arch"],"seeds":[1]},"budget":4)";

// Independent recomputation of a Target objective value (MG-274 definition) and Pareto front 0 with unknowns
// incomparable, from the values printed in the report.
std::optional<double> targetValue(std::optional<double> v, double lo, double hi) {
    if (!v) return std::nullopt;
    if (*v >= lo && *v <= hi) return 1.0;
    const double d = *v < lo ? lo - *v : *v - hi;
    return std::max(0.0, 1.0 - d / std::max(0.1, hi - lo));
}
bool dominates(const std::vector<std::optional<double>>& a, const std::vector<std::optional<double>>& b) {
    bool strict = false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!a[i] || !b[i]) return false;
        if (*a[i] < *b[i]) return false;
        if (*a[i] > *b[i]) strict = true;
    }
    return strict;
}

int cmdSelftest() {
    int detected = 0, total = 0;
    auto expect = [&](const std::string& what, const Status& st, const std::string& code) {
        ++total;
        if (!st.ok() && st.error().code == code) { ++detected; return; }
        std::fprintf(stderr, "MISSED %s: expected %s got %s\n", what.c_str(), code.c_str(), st.ok() ? "ok" : st.error().code.c_str());
    };
    auto briefStatus = [](const std::string& text) -> Status {
        auto b = parseLabBriefText(text);
        if (!b) return Status(b.error());
        auto r = runLabCycle(b.value());
        if (!r) return Status(r.error());
        return okStatus();
    };
    expect("bad json", briefStatus("{nope"), "lab.bad_json");
    expect("bad schema", briefStatus(R"({"schema":"x","version":1})"), "lab.bad_schema");
    expect("bad version", briefStatus(R"({"schema":"midigenesis.lab.brief","version":9})"), "lab.bad_version");
    expect("code field", briefStatus(brief(std::string(kTargets) + R"("code":"run me",)" + kSpace)), "lab.code_field");
    expect("nested code field", briefStatus(brief(std::string(kTargets) + R"("space":{"strategies":["contour_arch"],"seeds":[1],"script":"x"},"budget":4)")), "lab.code_field");
    expect("url field", briefStatus(brief(std::string(kTargets) + R"("url":"https://example.invalid",)" + kSpace)), "lab.code_field");
    expect("unknown key", briefStatus(brief(std::string(kTargets) + R"("colour":1,)" + kSpace)), "lab.unknown_key");
    expect("bad id", briefStatus(std::string(R"({"schema":"midigenesis.lab.brief","version":1,"id":"Bad Id","question":"q","hypothesis":"h","author":"a",)") + kTargets + kSpace + "}"), "lab.bad_id");
    expect("unknown metric", briefStatus(brief(std::string(R"("targets":[{"metric":"no.such","low":0,"high":1}],)") + kSpace)), "lab.unknown_metric");
    expect("audio metric", briefStatus(brief(std::string(R"("targets":[{"metric":"audio.peak_dbfs","low":0,"high":1}],)") + kSpace)), "lab.not_symbolic");
    expect("bad band", briefStatus(brief(std::string(R"("targets":[{"metric":"pitch.range_semitones","low":0.8,"high":0.2}],)") + kSpace)), "lab.bad_target");
    expect("no targets", briefStatus(brief(std::string(R"("targets":[],)") + kSpace)), "lab.bad_target");
    expect("too many targets", briefStatus(brief(std::string(R"("targets":[)") +
        R"({"metric":"pitch.range_semitones","low":0,"high":1},{"metric":"pitch.range_semitones","low":0,"high":1},{"metric":"pitch.range_semitones","low":0,"high":1},)"
        R"({"metric":"pitch.range_semitones","low":0,"high":1},{"metric":"pitch.range_semitones","low":0,"high":1},{"metric":"pitch.range_semitones","low":0,"high":1},)"
        R"({"metric":"pitch.range_semitones","low":0,"high":1}],)" + kSpace)), "lab.too_many_targets");
    expect("insufficient calibration", briefStatus(brief(std::string(R"("targets":[{"calibratedStyle":"no_such_style","metrics":["pitch.range_semitones"]}],)") + kSpace)), "lab.insufficient_calibration");
    expect("unknown strategy", briefStatus(brief(std::string(kTargets) + R"("space":{"strategies":["no_such_strategy"],"seeds":[1]},"budget":4)")), "lab.unknown_strategy");
    expect("empty space", briefStatus(brief(std::string(kTargets) + R"("space":{"category":"no_such_category","seeds":[1]},"budget":4)")), "lab.empty_space");
    expect("too many seeds", briefStatus(brief(std::string(kTargets) + R"("space":{"strategies":["contour_arch"],"seeds":[1,2,3,4,5,6,7,8,9]},"budget":4)")), "lab.too_many_seeds");
    expect("too many samples", briefStatus(brief(std::string(kTargets) + R"("space":{"strategies":["contour_arch"],"seeds":[1],"samples":9},"budget":4)")), "lab.too_many_samples");
    expect("budget", briefStatus(brief(std::string(kTargets) + R"("space":{"strategies":["contour_arch"],"seeds":[1]},"budget":257)")), "lab.budget");
    expect("bars", briefStatus(brief(std::string(kTargets) + R"("bars":17,)" + kSpace)), "lab.bad_bars");
    expect("too many strategies", briefStatus(brief(std::string(kTargets) + R"("space":{"category":"melody","maxStrategies":33,"seeds":[1]},"budget":4)")), "lab.too_many_strategies");

    // Refused and unstable candidates on a custom registry: recorded with a reason, never ranked or shortlisted.
    {
        GeneratorRegistry reg;
        StrategyInfo base;
        base.name = "lab selftest"; base.category = "labtest"; base.roles = {TrackRole::Lead}; base.description = "selftest"; base.provenance = "selftest fixture (MG-255)";
        StrategyInfo fails = base, flaky = base, steady = base;
        fails.id = "lab_fails"; flaky.id = "lab_flaky"; steady.id = "lab_steady";
        auto note = [](int pitch) { Note n; n.start = 0; n.duration = 480; n.pitch = pitch; n.velocity = 90; return n; };
        auto counter = std::make_shared<int>(0);
        reg.add(fails, [](const StrategyInput&, RandomStream&) { return Result<std::vector<Note>>::fail("test.refused", "refuses"); });
        reg.add(flaky, [counter, note](const StrategyInput&, RandomStream&) { return Result<std::vector<Note>>(std::vector<Note>{note(60 + (++*counter % 2))}); });
        reg.add(steady, [note](const StrategyInput&, RandomStream&) { return Result<std::vector<Note>>(std::vector<Note>{note(62), note(69)}); });
        auto b = parseLabBriefText(brief(std::string(kTargets) + R"("space":{"category":"labtest","seeds":[1]},"budget":8)"));
        auto rr = b ? runLabCycle(b.value(), reg) : Result<LabReport>(b.error());
        ++total;
        bool ok = rr.ok() && rr.value().evaluated == 3 && rr.value().refused == 1 && rr.value().unstable == 1 && rr.value().valid == 1 &&
                  rr.value().shortlist.size() == 1;
        if (ok)
            for (const auto& c : rr.value().candidates) {
                const bool valid = c.status == CandidateStatus::Valid;
                ok = ok && (valid ? c.rank == 1 && c.front == 0 : c.rank == 0 && c.front == -1 && !c.reason.empty() && c.id != rr.value().shortlist.front());
                ok = ok && (c.strategy != "lab_fails" || (c.status == CandidateStatus::Refused && c.reason == "test.refused"));
                ok = ok && (c.strategy != "lab_flaky" || c.status == CandidateStatus::Unstable);
            }
        if (ok) ++detected;
        else std::fprintf(stderr, "MISSED refused/unstable candidates\n");
    }

    // A small real cycle for the oracle and the promotion refusals.
    auto okBrief = parseLabBriefText(brief(R"("targets":[{"metric":"pitch.range_semitones","low":0.0,"high":1.0},{"metric":"rhythm.syncopation","low":0.0,"high":0.45}],)"
                                           R"("space":{"category":"melody","role":"lead","maxStrategies":6,"samples":2,"seeds":[1,2]},"budget":24)"));
    if (!okBrief) { std::fprintf(stderr, "selftest brief refused: %s\n", okBrief.error().message.c_str()); return 1; }
    auto rep = runLabCycle(okBrief.value());
    if (!rep) { std::fprintf(stderr, "selftest run failed: %s\n", rep.error().message.c_str()); return 1; }
    const LabReport& r = rep.value();
    // Oracle: objective values, inside-all flags, success and front-0 membership recomputed independently.
    ++total;
    bool oracleOk = r.evaluated == 24 && r.valid > 0;
    std::vector<const LabCandidate*> valid;
    bool anyInside = false;
    for (const auto& c : r.candidates) {
        if (c.status != CandidateStatus::Valid) continue;
        valid.push_back(&c);
        bool inside = true;
        for (std::size_t k = 0; k < r.targets.size(); ++k) {
            auto ov = targetValue(c.metricValues[k], r.targets[k].low, r.targets[k].high);
            if (ov.has_value() != c.objectiveValues[k].has_value() || (ov && std::fabs(*ov - *c.objectiveValues[k]) > 1e-12)) oracleOk = false;
            inside = inside && ov && *ov == 1.0;
        }
        if (inside != c.insideAll) oracleOk = false;
        anyInside = anyInside || inside;
    }
    if (anyInside != r.successful) oracleOk = false;
    for (const auto* a : valid) {
        bool dominated = false;
        for (const auto* b : valid) dominated = dominated || (a != b && dominates(b->objectiveValues, a->objectiveValues));
        if ((a->front == 0) == dominated) oracleOk = false;
    }
    if (oracleOk) ++detected;
    else std::fprintf(stderr, "MISSED oracle: objective/front recomputation differs\n");
    // Determinism of the whole report.
    ++total;
    auto rep2 = runLabCycle(okBrief.value());
    if (rep2 && labReportJson(rep2.value()).dump() == labReportJson(r).dump() && labReportMarkdown(rep2.value()) == labReportMarkdown(r)) ++detected;
    else std::fprintf(stderr, "MISSED determinism\n");
    // Disclaimer present, no quality wording claimed.
    ++total;
    if (labReportMarkdown(r).find(kLabDisclaimer) != std::string::npos && labReportJson(r)["disclaimer"].asString() == kLabDisclaimer) ++detected;
    else std::fprintf(stderr, "MISSED disclaimer\n");

    // Promotion refusals.
    auto review = [&](const std::string& body) -> Result<LabReview> {
        auto j = Json::parse(body);
        if (!j) return Result<LabReview>::fail("lab.bad_json", j.error().message);
        return parseLabReview(j.value());
    };
    auto promoteStatus = [&](const LabReport& rr, const std::string& body) -> Status {
        auto rv = review(body);
        if (!rv) return Status(rv.error());
        auto p = promoteCandidates(rr, rv.value());
        if (!p) return Status(p.error());
        return okStatus();
    };
    const std::string rvHead = R"({"schema":"midigenesis.lab.review","version":1,"reviewer":"selftest",)";
    std::string shortlisted = r.shortlist.empty() ? std::string("t-000") : r.shortlist.front();
    std::string notShort;
    for (const auto& c : r.candidates)
        if (c.status == CandidateStatus::Valid && std::find(r.shortlist.begin(), r.shortlist.end(), c.id) == r.shortlist.end()) { notShort = c.id; break; }
    expect("review mismatch", promoteStatus(r, rvHead + R"("cycle":"other","decisions":[{"candidate":")" + shortlisted + R"(","decision":"promote","note":"n"}]})"), "lab.review_mismatch");
    expect("unknown candidate", promoteStatus(r, rvHead + R"("cycle":"t","decisions":[{"candidate":"t-999","decision":"promote","note":"n"}]})"), "lab.unknown_candidate");
    if (!notShort.empty()) expect("not shortlisted", promoteStatus(r, rvHead + R"("cycle":"t","decisions":[{"candidate":")" + notShort + R"(","decision":"promote","note":"n"}]})"), "lab.not_shortlisted");
    expect("review code field", promoteStatus(r, rvHead + R"("cycle":"t","exec":"x","decisions":[]})"), "lab.code_field");
    expect("bad decision", promoteStatus(r, rvHead + R"("cycle":"t","decisions":[{"candidate":")" + shortlisted + R"(","decision":"maybe","note":"n"}]})"), "lab.bad_review");
    LabReport failed = r;
    failed.successful = false;
    expect("unsuccessful cycle", promoteStatus(failed, rvHead + R"("cycle":"t","decisions":[{"candidate":")" + shortlisted + R"(","decision":"promote","note":"n"}]})"), "lab.cycle_unsuccessful");
    // A promoted preset whose fingerprint no longer matches is caught on reproduction.
    if (r.successful && !r.shortlist.empty()) {
        auto pr = promoteCandidates(r, review(rvHead + R"("cycle":"t","decisions":[{"candidate":")" + shortlisted + R"(","decision":"promote","note":"n"}]})").value());
        ++total;
        if (pr && !pr.value().empty() && reproducePreset(pr.value().front()).ok()) ++detected;
        else std::fprintf(stderr, "MISSED promotion of a valid shortlisted candidate\n");
        if (pr && !pr.value().empty()) {
            auto bad = pr.value().front();
            bad.fingerprint = std::string(64, '0');
            expect("tampered preset", reproducePreset(bad), "lab.not_reproduced");
            auto j = promotedJson(pr.value());
            j["presets"].mutArray()[0]["shell"] = "x";
            auto pp = parsePromoted(j);
            expect("promoted code field", pp ? okStatus() : Status(pp.error()), "lab.code_field");
        }
    }
    std::printf("lab selftest: %s %d defects detected (of %d)\n", detected == total ? "all" : "only", detected, total);
    return detected == total ? 0 : 1;
}

// ---------------- shortlist-classes (MG-1232) ----------------
// A planted set built from one anchor melody in the catalog fixture context (D minor): transposed near-copies
// (octave up, octave down, up a fourth) and distinct members (inversion about the first note, retrograde). Every
// member goes through the lab's own shortlist decision (shortlistAdmits) in a fixed order; the report gives each
// member's decision and per-class keep and drop rates.
int cmdShortlistClasses(int argc, char** argv) {
    double threshold = kNearDuplicateDistance;
    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--threshold" && i + 1 < argc) {
            char* end = nullptr;
            threshold = std::strtod(argv[++i], &end);
            if (!end || *end != '\0' || !(threshold >= 0.0 && threshold <= 2.0)) { std::fprintf(stderr, "error: --threshold must be a number in 0..2\n"); return 2; }
        } else { std::fprintf(stderr, "error: unknown option %s\n", a.c_str()); return 2; }
    }
    const Context ctx = catalogFixtureContext();
    const Tick eighth = ctx.timeMap.ppq() / 2;
    const std::vector<int> anchor = {62, 65, 69, 67, 65, 64, 62, 60, 62, 64, 65, 67, 69, 70, 69, 67};
    auto melody = [&](const std::vector<int>& pitches) {
        std::vector<Note> out;
        for (std::size_t i = 0; i < pitches.size(); ++i) {
            Note n; n.start = static_cast<Tick>(i) * eighth; n.duration = eighth; n.pitch = pitches[i]; n.velocity = 90;
            out.push_back(n);
        }
        return out;
    };
    auto shifted = [&](int by) { std::vector<int> p = anchor; for (int& x : p) x += by; return p; };
    std::vector<int> inversion = anchor, retrograde(anchor.rbegin(), anchor.rend());
    for (int& x : inversion) x = 2 * anchor.front() - x;
    struct Member { std::string name, cls; std::vector<int> pitches; };
    const std::vector<Member> members = {
        {"anchor", "anchor", anchor},
        {"octave_up", "near-copy", shifted(12)}, {"octave_down", "near-copy", shifted(-12)}, {"up_fourth", "near-copy", shifted(5)},
        {"inversion", "distinct", inversion}, {"retrograde", "distinct", retrograde}};
    std::printf("shortlist classes: threshold %.3f\n", threshold);
    std::vector<SemanticDescriptor> kept;
    std::map<std::string, std::pair<int, int>> counts;  // class -> kept, dropped
    std::map<std::string, std::pair<bool, double>> decision;
    for (const auto& m : members) {
        const SemanticDescriptor d = semanticDescriptor(melody(m.pitches), ctx);
        double nearest = 1.0;
        const bool admit = shortlistAdmits(d, kept, threshold, &nearest);
        if (admit) kept.push_back(d);
        decision[m.name] = {admit, nearest};
        auto& c = counts[m.cls];
        (admit ? c.first : c.second) += 1;
        std::printf("member %s class=%s decision=%s nearest=%.3f\n", m.name.c_str(), m.cls.c_str(), admit ? "kept" : "dropped", nearest);
    }
    for (const char* cls : {"anchor", "near-copy", "distinct"}) {
        const auto c = counts[cls];
        const int n = c.first + c.second;
        if (n == 0) { std::printf("class %s kept=0 dropped=0 keep_rate=n/a drop_rate=n/a\n", cls); continue; }
        std::printf("class %s kept=%d dropped=%d keep_rate=%.3f drop_rate=%.3f\n", cls, c.first, c.second,
                    static_cast<double>(c.first) / n, static_cast<double>(c.second) / n);
    }
    const bool pairKept = decision["anchor"].first && decision["inversion"].first;
    std::printf("inversion pair kept: %s\n", pairKept ? "yes" : "no (FAIL)");
    std::vector<std::string> misses;
    for (const char* m : {"octave_up", "octave_down", "up_fourth"})
        if (decision[m].first) {
            misses.push_back(m);
            std::printf("filter miss: %s kept at distance %.3f\n", m, decision[m].second);
        }
    if (misses.empty()) std::printf("transposed near-copies dropped: all\n");
    const bool anyDropped = counts["near-copy"].second > 0;
    if (!pairKept) { std::printf("shortlist classes: FAIL (inversion pair not kept)\n"); return 1; }
    if (!anyDropped) { std::printf("shortlist classes: FAIL (no near-copy dropped)\n"); return 1; }
    std::printf("shortlist classes: ok\n");
    return 0;
}

// ---------------- report-field checks (MG-1261, MG-1262, MG-1265, MG-1272) ----------------
// Replays one committed cycle (by directory prefix, e.g. "c03") from its brief.
Result<LabReport> replayCycle(const fsys::path& root, const std::string& prefix) {
    for (const auto& dir : cycleDirs(root))
        if (dir.filename().string().rfind(prefix + "_", 0) == 0) {
            auto b = loadBrief(dir / "brief.json");
            if (!b) return Result<LabReport>(b.error());
            return runLabCycle(b.value());
        }
    return Result<LabReport>::fail("io.read", "no committed cycle " + prefix);
}
// Committed report.json of every cycle (reproduced byte for byte by catalog.discovery_lab).
std::vector<std::pair<std::string, Json>> committedReports(const fsys::path& root) {
    std::vector<std::pair<std::string, Json>> out;
    for (const auto& dir : cycleDirs(root))
        if (auto text = readFile(dir / "report.json"))
            if (auto j = Json::parse(*text)) out.emplace_back(dir.filename().string(), j.value());
    return out;
}
int finish(const char* name, const std::vector<std::string>& problems, const std::string& okText) {
    for (const auto& p : problems) std::printf("FAIL %s\n", p.c_str());
    if (problems.empty()) { std::printf("lab %s: %s\n", name, okText.c_str()); return 0; }
    std::printf("lab %s: %zu problems\n", name, problems.size());
    return 1;
}

// MG-1261: sampled candidates whose notes equal the default candidate's are flagged, and only those.
std::vector<std::string> noEffectProblems(const LabReport& r) {
    std::vector<std::string> p;
    const std::string pre = r.brief + "-";
    auto flag = [&](const std::string& id) { const LabCandidate* c = r.candidate(pre + id); return c ? c->noEffectOf : std::string("(missing)"); };
    if (flag("002") != pre + "000") p.push_back(pre + "002 not flagged no_effect against " + pre + "000");
    const LabCandidate* second = r.candidate(pre + "001");  // MG-2138: the listed candidate when seed 2 gave the same notes
    if (!second || flag("003") != second->id) p.push_back(pre + "003 not flagged no_effect against " + pre + "001");
    std::size_t n = 0;
    for (const auto& c : r.candidates) {
        if (c.noEffectOf.empty()) continue;
        ++n;
        const LabCandidate* d = r.candidate(c.noEffectOf);
        if (c.sample == 0) p.push_back(c.id + " is a default candidate but flagged");
        if (!d || d->fingerprint != c.fingerprint) p.push_back(c.id + " flagged against a different fingerprint");
    }
    if (n != r.noEffect) p.push_back("noEffect count differs from the flagged candidates");
    if (labReportMarkdown(r).find("## Sampled values with no effect") == std::string::npos) p.push_back("markdown section missing");
    return p;
}
int cmdNoEffect(int argc, char** argv) {
    if (argc != 3) return 2;
    const fsys::path root = pathFromUtf8(argv[2]);
    auto r = replayCycle(root, "c03");
    if (!r) { std::printf("FAIL c03 replay: %s\n", r.error().message.c_str()); return 1; }
    std::vector<std::string> problems = noEffectProblems(r.value());
    // Planted defect: the same report with every flag removed must be refused.
    LabReport planted = r.value();
    for (auto& c : planted.candidates) c.noEffectOf.clear();
    planted.noEffect = 0;
    if (noEffectProblems(planted).empty()) problems.push_back("planted flag-free report was not refused");
    // Every committed report: a flag only where the sampled candidate's fingerprint equals its default's.
    for (const auto& [name, j] : committedReports(root)) {
        std::map<std::string, std::string> fp;
        for (const auto& c : j["candidates"].asArray()) fp[c["id"].asString()] = c["fingerprint"].asString();
        for (const auto& c : j["candidates"].asArray())
            if (c.contains("flag") && fp[c["sameAs"].asString()] != c["fingerprint"].asString()) problems.push_back(name + ": " + c["id"].asString() + " flagged against a different fingerprint");
    }
    return finish("no-effect", problems, "c03 flags ok, planted flag-free report refused");
}

// MG-1262: seed sensitivity with default parameters (seeds 1 and 2).
using SensitivityFn = std::function<std::optional<bool>(const GeneratorRegistry&, const std::string&, const StrategyInput&)>;
std::vector<std::string> sensitivityProblems(const SensitivityFn& measure) {
    std::vector<std::string> p;
    const auto& reg = GeneratorRegistry::builtin();
    auto check = [&](const GeneratorRegistry& rg, const std::string& id, bool expected) {
        auto info = rg.info(id);
        if (!info) { p.push_back("unknown strategy " + id); return; }
        auto v = measure(rg, id, catalogFixtureInput(info.value()));
        std::printf("strategy %s seed_sensitive=%s (expected %s)\n", id.c_str(), v ? (*v ? "true" : "false") : "unknown", expected ? "true" : "false");
        if (!v || *v != expected) p.push_back(id + " measured " + (v ? (*v ? "true" : "false") : "unknown") + ", expected " + (expected ? "true" : "false"));
    };
    check(reg, "catalan_contour", false);
    check(reg, "contour_arch", true);
    // A planted strategy that ignores its seed (same two notes for every seed) must measure false.
    GeneratorRegistry planted;
    StrategyInfo info;
    info.id = "planted_seed_blind"; info.name = "planted seed-blind"; info.category = "labtest"; info.roles = {TrackRole::Lead};
    info.description = "test fixture"; info.provenance = "test fixture (MG-1262)";
    planted.add(info, [](const StrategyInput&, RandomStream&) {
        Note a; a.start = 0; a.duration = 480; a.pitch = 62; a.velocity = 90;
        Note b = a; b.start = 480; b.pitch = 65;
        return Result<std::vector<Note>>(std::vector<Note>{a, b});
    });
    check(planted, "planted_seed_blind", false);
    return p;
}
int cmdSeedSensitive(int argc, char** argv) {
    if (argc != 3) return 2;
    const fsys::path root = pathFromUtf8(argv[2]);
    std::vector<std::string> problems = sensitivityProblems(measureSeedSensitivity);
    // Planted defect: a measurement that always answers true must be caught.
    std::printf("planted stand-in (always true):\n");
    if (sensitivityProblems([](const GeneratorRegistry&, const std::string&, const StrategyInput&) { return std::optional<bool>(true); }).empty())
        problems.push_back("an always-true measurement was not detected");
    auto r = replayCycle(root, "c04");
    if (!r) problems.push_back("c04 replay: " + r.error().message);
    else {
        auto it = r.value().seedSensitivity.find("catalan_contour");
        if (it == r.value().seedSensitivity.end() || !it->second || *it->second) problems.push_back("c04 report does not list catalan_contour as seed-insensitive");
        if (labReportMarkdown(r.value()).find("Seed-insensitive strategies (seeds 1 and 2 give the same notes with default parameters): ") == std::string::npos)
            problems.push_back("c04 markdown line missing");
    }
    for (const auto& [name, j] : committedReports(root))
        for (const auto& c : j["candidates"].asArray())
            if (!j["seedSensitivity"].contains(c["strategy"].asString())) { problems.push_back(name + ": no seed sensitivity for " + c["strategy"].asString()); break; }
    return finish("seed-sensitive", problems, "ok");
}

// MG-1265: raw semitones beside the normalised value and band.
std::vector<std::string> rawProblems(const LabReport& r) {
    std::vector<std::string> p;
    const std::string md = labReportMarkdown(r);
    if (md.find("| `pitch.range_semitones` | 0.2000 .. 0.6000 (12 .. 36 semitones) |") == std::string::npos) p.push_back("c04 band without raw semitones");
    const LabCandidate* c = r.candidate(r.brief + "-002");
    std::size_t k = 0;
    while (k < r.targets.size() && r.targets[k].metric != "pitch.range_semitones") ++k;
    if (!c || c->strategy != "collatz_melody" || k >= r.targets.size() || k >= c->rawValues.size() || !c->rawValues[k] || *c->rawValues[k] != 18.0 ||
        !c->metricValues[k] || std::fabs(*c->metricValues[k] - 0.3) > 1e-12)
        p.push_back(r.brief + "-002 is not collatz_melody at 0.3000 = 18 semitones");
    // -002 is not in the Markdown tables (top 10 and shortlist); the first shortlisted candidate's cell is checked instead.
    const LabCandidate* top = r.shortlist.empty() ? nullptr : r.candidate(r.shortlist.front());
    if (!top || k >= top->rawValues.size() || !top->rawValues[k] || !top->metricValues[k]) p.push_back("no shortlisted candidate with a raw value");
    else {
        char cell[64];
        std::snprintf(cell, sizeof cell, "%.4f (%g semitones)", *top->metricValues[k], *top->rawValues[k]);
        if (md.find(cell) == std::string::npos) p.push_back(std::string("markdown cell '") + cell + "' missing");
    }
    for (const auto& x : r.candidates) {
        if (x.status != CandidateStatus::Valid) continue;
        for (std::size_t t = 0; t < r.targets.size(); ++t) {
            const bool semitone = !r.targets[t].units.empty();
            const bool has = t < x.rawValues.size() && x.rawValues[t].has_value();
            if (semitone && r.targets[t].rawScale > 0 && has && x.metricValues[t] &&
                std::fabs(std::min(1.0, *x.rawValues[t] / r.targets[t].rawScale) - *x.metricValues[t]) > 1e-9)
                p.push_back(x.id + ": raw and normalised values disagree for " + r.targets[t].metric);
        }
    }
    return p;
}
int cmdRawSemitones(int argc, char** argv) {
    if (argc != 3) return 2;
    const fsys::path root = pathFromUtf8(argv[2]);
    auto r = replayCycle(root, "c04");
    if (!r) { std::printf("FAIL c04 replay: %s\n", r.error().message.c_str()); return 1; }
    std::vector<std::string> problems = rawProblems(r.value());
    LabReport planted = r.value();
    for (auto& t : planted.targets) { t.units.clear(); t.rawScale = 0; }
    for (auto& c : planted.candidates) c.rawValues.clear();
    if (rawProblems(planted).empty()) problems.push_back("planted raw-free report was not refused");
    // Every committed report: a raw band exactly on the semitone targets.
    for (const auto& [name, j] : committedReports(root))
        for (const auto& t : j["targets"].asArray()) {
            const analysis::MetricSpec* spec = analysis::findMetricSpec(t["metric"].asString());
            const bool semitone = spec && spec->units.rfind("semitones", 0) == 0;
            if (semitone != t.contains("units")) problems.push_back(name + ": " + t["metric"].asString() + (semitone ? " lacks" : " has") + " raw units");
        }
    return finish("raw-semitones", problems, "c04 band and -002 (18 semitones beside 0.3000) ok, planted raw-free report refused");
}

// MG-1272: band scope and the single-role warning.
using ScopeFn = std::function<LabBandScope(const std::string&, std::optional<TrackRole>)>;
std::vector<std::string> scopeProblems(const ScopeFn& rule, const std::map<std::string, LabReport>& cycles) {
    std::vector<std::string> p;
    for (const auto& [prefix, r] : cycles) {
        const TrackRole role = r.candidates.empty() ? TrackRole::Lead : r.candidates.front().role;
        for (const auto& t : r.targets) {
            const LabBandScope s = rule(t.origin, role);
            const bool calibrated = t.origin.rfind("calibrated:", 0) == 0;
            if (s.scope != (calibrated ? "whole_piece" : "as_stated")) p.push_back(prefix + " " + t.metric + ": scope " + s.scope);
            if (s.warn != calibrated) p.push_back(prefix + " " + t.metric + " (" + roleName(role) + "): warning " + (s.warn ? "given" : "missing"));
        }
    }
    const LabBandScope whole = rule("calibrated:pop_rock", std::nullopt);
    if (whole.scope != "whole_piece" || whole.warn) p.push_back("whole-song material: expected scope=whole_piece and no warning");
    for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i)
        if (!rule("calibrated:pop_rock", static_cast<TrackRole>(i)).warn) p.push_back("no warning for single role " + roleName(static_cast<TrackRole>(i)));
    return p;
}
int cmdBandScope(int argc, char** argv) {
    if (argc != 3) return 2;
    const fsys::path root = pathFromUtf8(argv[2]);
    std::map<std::string, LabReport> cycles;
    std::vector<std::string> problems;
    for (const char* c : {"c01", "c02", "c03", "c04"}) {
        auto r = replayCycle(root, c);
        if (!r) { problems.push_back(std::string(c) + " replay: " + r.error().message); continue; }
        cycles[c] = r.value();
    }
    if (!problems.empty()) return finish("band-scope", problems, "");
    problems = scopeProblems(labBandScope, cycles);
    // The reports themselves: one warning per calibrated target in c01..c03, none in c04.
    for (const auto& [prefix, r] : cycles) {
        std::size_t calibrated = 0;
        for (const auto& t : r.targets) calibrated += t.origin.rfind("calibrated:", 0) == 0;
        if (r.scopeWarnings.size() != calibrated) problems.push_back(prefix + ": " + std::to_string(r.scopeWarnings.size()) + " warnings for " + std::to_string(calibrated) + " calibrated targets");
        const std::string md = labReportMarkdown(r);
        if ((md.find("Warning: `") != std::string::npos) != (calibrated > 0)) problems.push_back(prefix + ": markdown warning presence wrong");
    }
    const std::string c02 = labReportMarkdown(cycles["c02"]);
    if (c02.find("Warning: `harmony.chord_tone_ratio` uses a whole-piece band (calibrated:common_practice, scope=whole_piece) on single-role material (bass); "
                 "the band was measured on whole pieces, not on one bass track.") == std::string::npos)
        problems.push_back("c02: chord_tone_ratio warning text missing");
    int planted = 0;
    ScopeFn bassOnly = [](const std::string& origin, std::optional<TrackRole> m) {
        LabBandScope s = labBandScope(origin, m); s.warn = s.warn && m == TrackRole::Bass; return s; };
    ScopeFn everyRun = [](const std::string& origin, std::optional<TrackRole> m) { LabBandScope s = labBandScope(origin, m); s.warn = true; return s; };
    if (!scopeProblems(bassOnly, cycles).empty()) ++planted; else problems.push_back("planted 'bass only' rule not detected");
    if (!scopeProblems(everyRun, cycles).empty()) ++planted; else problems.push_back("planted 'warn on every run' rule not detected");
    return finish("band-scope", problems, "c01 lead, c02 bass, c03 drums warned; c04 and whole song silent; " + std::to_string(planted) + " planted defects detected");
}

// ---------------- role-guard (MG-2132) ----------------
// Independent reading of a report: fill or groove by the words of the strategy id; within-class ranks; shortlist
// strategy/value pairs; dead zones regrouped from the candidates' provenance.
bool fillWord(const std::string& id) {
    std::stringstream ss(id);
    std::string w;
    while (std::getline(ss, w, '_'))
        if (w == "fill" || w == "fills") return true;
    return false;
}
std::vector<std::string> roleGuardProblems(const LabReport& r, bool wantBoth, bool wantDeadZone) {
    std::vector<std::string> p;
    const std::string pre = r.brief + ": ";
    std::vector<const LabCandidate*> drums;
    for (const auto& c : r.candidates)
        if (c.status == CandidateStatus::Valid && c.role == TrackRole::Drums) drums.push_back(&c);
    const bool fills = std::any_of(drums.begin(), drums.end(), [](const LabCandidate* c) { return fillWord(c->strategy); });
    const bool grooves = std::any_of(drums.begin(), drums.end(), [](const LabCandidate* c) { return !fillWord(c->strategy); });
    if (fills && grooves) {
        std::map<std::string, std::vector<std::size_t>> ranks;
        for (const auto* c : drums) {
            const std::string want = fillWord(c->strategy) ? "drum_fill" : "drum_groove";
            if (c->rankClass != want) p.push_back(pre + c->id + " class '" + c->rankClass + "', expected " + want);
            ranks[want].push_back(c->rank);
        }
        for (auto& [cls, rs] : ranks) {
            std::sort(rs.begin(), rs.end());
            for (std::size_t i = 0; i < rs.size(); ++i)
                if (rs[i] != i + 1) { p.push_back(pre + cls + " ranks are not 1.." + std::to_string(rs.size()) + " (fills ranked against grooves)"); break; }
        }
        if (wantBoth) {
            bool sf = false, sg = false;
            for (const auto& id : r.shortlist)
                if (const LabCandidate* c = r.candidate(id); c && c->role == TrackRole::Drums) (fillWord(c->strategy) ? sf : sg) = true;
            if (!sf || !sg) p.push_back(pre + "shortlist lacks a fill or a groove");
        }
    } else if (wantBoth) {
        p.push_back(pre + "cycle holds no fills and grooves");
    }
    for (std::size_t i = 0; i < r.shortlist.size(); ++i)
        for (std::size_t j = i + 1; j < r.shortlist.size(); ++j) {
            const LabCandidate* a = r.candidate(r.shortlist[i]);
            const LabCandidate* b = r.candidate(r.shortlist[j]);
            if (a && b && a->strategy == b->strategy && a->metricValues == b->metricValues)
                p.push_back(pre + "shortlist holds " + a->id + " and " + b->id + " of " + a->strategy + " with equal values");
        }
    // Dead zones regrouped: (strategy, role, seed, fingerprint) groups of 2+ valid candidates with different params.
    std::map<std::string, std::vector<const LabCandidate*>> groups;
    for (const auto& c : r.candidates)
        if (c.status == CandidateStatus::Valid)
            groups[c.strategy + "|" + roleName(c.role) + "|" + std::to_string(c.seed) + "|" + c.fingerprint].push_back(&c);
    std::set<std::string> expected, reported;
    for (const auto& [k, g] : groups) {
        if (g.size() < 2) continue;
        bool differ = false;
        for (const auto* c : g) differ = differ || c->params != g.front()->params;
        if (!differ) continue;
        std::string ids;
        for (const auto* c : g) ids += c->id + ",";
        expected.insert(g.front()->strategy + ":" + std::to_string(g.front()->seed) + ":" + ids);
    }
    for (const auto& z : r.deadZones) {
        std::string ids;
        for (const auto& id : z.candidates) ids += id + ",";
        reported.insert(z.strategy + ":" + std::to_string(z.seed) + ":" + ids);
        if (z.params.empty()) p.push_back(pre + "dead zone of " + z.strategy + " names no parameter");
    }
    if (expected != reported) p.push_back(pre + "dead zones differ from the regrouped candidates (" + std::to_string(expected.size()) + " expected, " + std::to_string(reported.size()) + " reported)");
    if (wantDeadZone && expected.empty()) p.push_back(pre + "no dead zone found");
    return p;
}

int cmdRoleGuard(int argc, char** argv) {
    if (argc != 3) return 2;
    const fsys::path root = pathFromUtf8(argv[2]);
    std::vector<std::string> problems;
    auto c03 = replayCycle(root, "c03");
    auto c08 = replayCycle(root, "c08");
    if (!c03 || !c08) { std::printf("FAIL replay of c03 or c08\n"); return 1; }
    for (auto& s : roleGuardProblems(c03.value(), false, true)) problems.push_back(s);
    for (auto& s : roleGuardProblems(c08.value(), true, false)) problems.push_back(s);
    bool c03Zone = false;
    for (const auto& z : c03.value().deadZones) c03Zone = c03Zone || z.strategy == "drums_ambient_pulse";
    if (!c03Zone) problems.push_back("c03: no dead zone for drums_ambient_pulse");
    // Every committed report: no strategy holds two slots with equal values.
    std::size_t cycles = 0;
    for (const auto& dir : cycleDirs(root)) {
        auto b = loadBrief(dir / "brief.json");
        if (!b) continue;
        auto r = runLabCycle(b.value());
        if (!r) { problems.push_back(dir.filename().string() + ": run failed"); continue; }
        ++cycles;
        for (std::size_t i = 0; i < r.value().shortlist.size(); ++i)
            for (std::size_t j = i + 1; j < r.value().shortlist.size(); ++j) {
                const LabCandidate* a = r.value().candidate(r.value().shortlist[i]);
                const LabCandidate* bb = r.value().candidate(r.value().shortlist[j]);
                if (a && bb && a->strategy == bb->strategy && a->metricValues == bb->metricValues)
                    problems.push_back(r.value().brief + ": equal-valued entries of " + a->strategy);
            }
    }
    // Planted reports.
    int refused = 0;
    {   // 1. fills ranked against grooves: drum ranks renumbered jointly.
        LabReport bad = c08.value();
        std::vector<LabCandidate*> drums;
        for (auto& c : bad.candidates) if (c.status == CandidateStatus::Valid && c.role == TrackRole::Drums) drums.push_back(&c);
        std::stable_sort(drums.begin(), drums.end(), [](const LabCandidate* a, const LabCandidate* b) { return a->rank < b->rank; });
        for (std::size_t i = 0; i < drums.size(); ++i) drums[i]->rank = i + 1;
        if (!roleGuardProblems(bad, true, false).empty()) ++refused; else problems.push_back("planted joint ranking not refused");
    }
    {   // 2. one strategy fills three slots with equal values.
        LabReport bad = c08.value();
        std::map<std::string, std::vector<LabCandidate*>> by;
        for (auto& c : bad.candidates) if (c.status == CandidateStatus::Valid) by[c.strategy].push_back(&c);
        for (auto& [s, cs] : by)
            if (cs.size() >= 3) {
                bad.shortlist.clear();
                for (int k = 0; k < 3; ++k) { cs[k]->metricValues = cs[0]->metricValues; bad.shortlist.push_back(cs[k]->id); }
                break;
            }
        if (!roleGuardProblems(bad, false, false).empty()) ++refused; else problems.push_back("planted three equal slots not refused");
    }
    {   // 3. a dead zone dropped.
        LabReport bad = c03.value();
        bad.deadZones.clear();
        if (!roleGuardProblems(bad, false, true).empty()) ++refused; else problems.push_back("planted dropped dead zone not refused");
    }
    return finish("role-guard", problems, std::to_string(cycles) + " cycles checked, " + std::to_string(refused) + "/3 planted reports refused, 0 problems");
}

// ---------------- MG-2138: seed duplicates, band and factor warnings ----------------
// Three small strategies: one that ignores its seed, one that uses it, one whose notes follow a parameter.
GeneratorRegistry guardRegistry() {
    GeneratorRegistry reg;
    StrategyInfo base;
    base.name = "lab guard"; base.category = "labguard"; base.roles = {TrackRole::Lead}; base.description = "guard"; base.provenance = "guard fixture (MG-2138)";
    const auto note = [](int start, int pitch) { Note n; n.start = start; n.duration = 480; n.pitch = pitch; n.velocity = 90; return n; };
    StrategyInfo fixed = base, seeded = base, shaped = base;
    fixed.id = "guard_fixed"; seeded.id = "guard_seeded"; shaped.id = "guard_shaped";
    ParamSpec width;
    width.name = "width"; width.min = 0; width.max = 24; width.def = 12;
    shaped.params = {width};
    reg.add(fixed, [note](const StrategyInput&, RandomStream&) { return Result<std::vector<Note>>(std::vector<Note>{note(0, 62), note(480, 69)}); });
    reg.add(seeded, [note](const StrategyInput&, RandomStream& rs) {
        std::vector<Note> notes{note(0, 62)};
        for (int i = 1; i < 6; ++i) notes.push_back(note(i * 480, 60 + static_cast<int>(rs.next() % 12)));
        return Result<std::vector<Note>>(notes);
    });
    reg.add(shaped, [note](const StrategyInput& in, RandomStream&) {
        return Result<std::vector<Note>>(std::vector<Note>{note(0, 60), note(480, 60 + static_cast<int>(in.params.at("width")))});
    });
    return reg;
}
Result<LabReport> guardCycle(const std::string& strategies, const std::string& band, const std::string& rest) {
    static const GeneratorRegistry reg = guardRegistry();
    auto b = parseLabBriefText(R"({"schema":"midigenesis.lab.brief","version":1,"id":"t","question":"q","hypothesis":"h","author":"a","seed":1,"targets":[{"metric":"pitch.range_semitones",)" +
                               band + R"(}],"space":{"strategies":[)" + strategies + "]," + rest + "}");
    if (!b) return Result<LabReport>(b.error());
    return runLabCycle(b.value(), reg);
}

// Independent reading of the report text: two listed valid candidates that differ only in the seed with one fingerprint.
std::vector<std::string> duplicatePairs(const Json& report) {
    std::vector<std::string> p;
    std::map<std::string, std::string> seen;
    for (const auto& c : report["candidates"].asArray()) {
        if (c["status"].asString() != "valid") continue;
        const std::string key = c["strategy"].asString() + " " + c["role"].asString() + " " + c["params"].dump() + " " + c["fingerprint"].asString();
        if (!seen.emplace(key, c["id"].asString()).second) p.push_back(c["id"].asString() + " repeats " + seen[key]);
    }
    return p;
}
int cmdSeedDuplicates(int argc, char** argv) {
    if (argc != 3) return 2;
    std::vector<std::string> problems;
    auto r = guardCycle(R"("guard_fixed","guard_seeded")", R"("low":0.1,"high":0.6)", R"("seeds":[1,2,3]},"budget":8)");
    if (!r) { std::printf("FAIL guard cycle: %s\n", r.error().message.c_str()); return 1; }
    const LabReport& rep = r.value();
    const Json report = labReportJson(rep);
    for (const auto& d : duplicatePairs(report)) problems.push_back("listed per seed: " + d);
    if (rep.combinations != 6 || rep.evaluated != 4 || rep.duplicates != 2 || rep.valid != 4 || rep.candidates.size() != 4)
        problems.push_back("the counts are not 6 combinations, 4 evaluated, 2 duplicates");
    if (report["candidates"].asArray().front()["sameNotesSeeds"].dump() != "[2,3]") problems.push_back("the listed candidate does not name seeds 2 and 3");
    if (rep.candidate("t-001") != &rep.candidates.front() || rep.candidate("t-002") != &rep.candidates.front())
        problems.push_back("the id of a skipped duplicate does not lead to the listed candidate");
    if (!rep.candidate("t-003") || rep.candidate("t-003")->strategy != "guard_seeded" || rep.candidate("t-003")->id != "t-003")
        problems.push_back("the ids after a skipped duplicate changed");
    if (labReportMarkdown(rep).find("Skipped duplicates: 2 ") == std::string::npos) problems.push_back("the readable report does not count the duplicates");
    // Planted: the duplicate listed once more must be found.
    LabReport planted = rep;
    planted.candidates.push_back(planted.candidates.front());
    planted.candidates.back().id = "t-001";
    planted.candidates.back().seed = 2;
    if (duplicatePairs(labReportJson(planted)).size() != 1) problems.push_back("a planted duplicate per seed was not refused");
    std::size_t cycles = 0;
    for (const auto& [name, j] : committedReports(pathFromUtf8(argv[2]))) {
        ++cycles;
        for (const auto& d : duplicatePairs(j)) problems.push_back(name + ": listed per seed: " + d);
    }
    if (cycles == 0) problems.push_back("no recorded cycle was read");
    return finish("seed-duplicates", problems, std::to_string(cycles) + " recorded cycles without a duplicate per seed, planted duplicate refused");
}

int cmdBandWarning() {
    std::vector<std::string> problems;
    const std::string space = R"("seeds":[1],"samples":4},"budget":8)", text = "does not separate the candidates";
    auto blunt = guardCycle(R"("guard_shaped","guard_seeded")", R"("low":0.0,"high":1.0)", space);
    if (!blunt || blunt.value().bandWarnings.size() != 1 || blunt.value().bandWarnings.front().metric != "pitch.range_semitones" ||
        blunt.value().bandWarnings.front().candidates != blunt.value().valid || labReportMarkdown(blunt.value()).find(text) == std::string::npos ||
        labReportJson(blunt.value())["bandWarnings"].size() != 1)
        problems.push_back("no warning for a band that holds every candidate");
    auto sharp = guardCycle(R"("guard_shaped","guard_seeded")", R"("low":0.1,"high":0.15)", space);
    if (!sharp || !sharp.value().bandWarnings.empty() || labReportMarkdown(sharp.value()).find(text) != std::string::npos ||
        labReportJson(sharp.value()).contains("bandWarnings"))
        problems.push_back("a warning for a band that separates the candidates");
    auto single = guardCycle(R"("guard_fixed")", R"("low":0.0,"high":1.0)", R"("seeds":[1]},"budget":8)");
    if (!single || single.value().valid != 1 || !single.value().bandWarnings.empty()) problems.push_back("a warning for one candidate");
    return finish("band-warning", problems, "shown for the band that holds all, silent for a separating band and for one candidate");
}

int cmdFactorWarning() {
    std::vector<std::string> problems;
    const std::string band = R"("low":0.1,"high":0.6)", factor = R"(,"factor":"width")", text = "the factor of the hypothesis, `width`,";
    const auto reasonOf = [](const Result<LabReport>& r) {
        if (!r) return "error " + r.error().message;
        return r.value().factorWarning ? r.value().factorWarning->reason : std::string("none");
    };
    auto unvaried = guardCycle(R"("guard_shaped")", band, R"("seeds":[1,2]},"budget":8)" + factor);
    if (reasonOf(unvaried) != "unvaried" || labReportMarkdown(unvaried.value()).find(text) == std::string::npos ||
        labReportJson(unvaried.value())["factorWarning"]["factor"].asString() != "width")
        problems.push_back("no warning for a factor with one value: " + reasonOf(unvaried));
    auto unknown = guardCycle(R"("guard_fixed")", band, R"("seeds":[1]},"budget":8)" + factor);
    if (reasonOf(unknown) != "not_a_parameter") problems.push_back("no warning for a factor that no strategy has: " + reasonOf(unknown));
    auto varied = guardCycle(R"("guard_shaped")", band, R"("seeds":[1],"samples":4},"budget":8)" + factor);
    if (reasonOf(varied) != "none" || labReportMarkdown(varied.value()).find(text) != std::string::npos) problems.push_back("a warning for a varied factor: " + reasonOf(varied));
    auto unnamed = guardCycle(R"("guard_shaped")", band, R"("seeds":[1]},"budget":8)");
    if (reasonOf(unnamed) != "none") problems.push_back("a warning without a named factor: " + reasonOf(unnamed));
    auto bad = guardCycle(R"("guard_shaped")", band, R"("seeds":[1]},"budget":8,"factor":"Not a name")");
    if (bad || bad.error().code != "lab.bad_brief") problems.push_back("a malformed factor is accepted");
    return finish("factor-warning", problems, "shown for an unvaried and an unknown factor, silent for a varied one and without a factor");
}

// MG-1820: what is wrong with one product file that holds lab presets or asks for them; empty when it is in order. A promoted
// preset may be in the product only with a recorded review by the owner, and the product has no code that loads the lab's file.
std::string shipProblem(const std::string& name, const std::string& text) {
    if (name.find("discovery_lab.") != std::string::npos) return {};  // the lab itself
    for (const char* call : {"kLabPromotedSchema", "parsePromoted", "promoteCandidates", "lab/promoted.json"})
        if (text.find(call) != std::string::npos) return name + ": product code uses " + call;
    if (text.find(kLabPromotedSchema) == std::string::npos) return {};
    const auto j = Json::parse(text);
    const auto presets = j ? parsePromoted(j.value()) : Result<std::vector<PromotedPreset>>(j.error());
    if (!presets) return name + ": names the schema of promoted lab presets but is no such file";
    for (const auto& p : presets.value())
        if (p.note.empty() || p.reviewer.rfind("owner", 0) != 0) return name + ": " + p.candidate + " has no review by the owner (reviewer: " + p.reviewer + ")";
    return {};
}

int cmdShipGuard(int argc, char** argv) {
    if (argc != 3) return 2;
    const fsys::path root = pathFromUtf8(argv[2]);
    std::vector<std::string> problems;
    std::size_t files = 0;
    for (const char* folder : {"resources", "src", "include", "cmake", "plugins"}) {
        std::error_code ec;
        for (const auto& e : fsys::recursive_directory_iterator(root / folder, ec)) {
            if (!e.is_regular_file()) continue;
            const auto text = readFile(e.path());
            if (!text) { problems.push_back("unreadable: " + e.path().generic_string()); continue; }
            ++files;
            if (const auto p = shipProblem(e.path().lexically_relative(root).generic_string(), *text); !p.empty()) problems.push_back(p);
        }
        if (ec) problems.push_back(std::string("cannot list ") + folder);
    }
    if (files < 100) problems.push_back("only " + std::to_string(files) + " product files were read");

    // Planted: the committed presets (reviewed by an agent) as a product file, without a reviewer, with the owner's review, and
    // product code that loads the lab's file.
    const auto committed = readFile(root / "tests" / "fixtures" / "lab" / "promoted.json");
    const auto doc = committed ? Json::parse(*committed) : Result<Json>::fail("io.read", "missing");
    if (!doc || !doc.value()["presets"].isArray() || doc.value()["presets"].asArray().empty()) {
        problems.push_back("tests/fixtures/lab/promoted.json has no preset to plant");
        return finish("ship-guard", problems, "");
    }
    const auto reviewedBy = [&](const char* reviewer) {
        Json d = doc.value();
        for (auto& p : d["presets"].mutArray()) p["reviewer"] = std::string(reviewer);
        return shipProblem("resources/presets/lab.json", d.dump(1));
    };
    if (shipProblem("resources/presets/lab.json", *committed).empty()) problems.push_back("planted: presets without the owner's review pass");
    if (reviewedBy("").empty()) problems.push_back("planted: presets without a reviewer pass");
    if (const auto p = reviewedBy("owner, 2027-01-02"); !p.empty()) problems.push_back("presets with the owner's review are refused: " + p);
    if (shipProblem("src/app/presets.cpp", "auto p = gen::parsePromoted(doc);").empty()) problems.push_back("planted: product code that loads the lab's file passes");
    return finish("ship-guard", problems, "no lab preset in the product without the owner's review, 3 planted cases refused");
}
}  // namespace

MG_TEST_MAIN_ARGS(lab_tool, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: lab_tool run BRIEF [--out-dir D] | promote ROOT | check ROOT | selftest\n"); return 2; }
    const std::string cmd = argv[1];
    try {
        if (cmd == "run") return cmdRun(argc, argv);
        if (cmd == "promote") return cmdPromote(argc, argv);
        if (cmd == "check") return cmdCheck(argc, argv);
        if (cmd == "selftest") return cmdSelftest();
        if (cmd == "shortlist-classes") return cmdShortlistClasses(argc, argv);
        if (cmd == "no-effect") return cmdNoEffect(argc, argv);
        if (cmd == "seed-sensitive") return cmdSeedSensitive(argc, argv);
        if (cmd == "raw-semitones") return cmdRawSemitones(argc, argv);
        if (cmd == "band-scope") return cmdBandScope(argc, argv);
        if (cmd == "role-guard") return cmdRoleGuard(argc, argv);
        if (cmd == "seed-duplicates") return cmdSeedDuplicates(argc, argv);
        if (cmd == "band-warning") return cmdBandWarning();
        if (cmd == "factor-warning") return cmdFactorWarning();
        if (cmd == "ship-guard") return cmdShipGuard(argc, argv);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown command\n");
    return 2;
}
