// MG-255 discovery lab tool (Qt-free, links mg_core only; no network, no process launch, no code loading).
//   lab_tool run BRIEF.json [--out-dir DIR]   run one research cycle, write report.json + report.md
//   lab_tool promote ROOT                     rebuild docs/lab/promoted.json from every cycle's review
//   lab_tool check ROOT                       CTest catalog.discovery_lab: reproduce every committed cycle exactly
//   lab_tool selftest                         CTest catalog.discovery_lab_negative: negative table + independent oracle
//   lab_tool shortlist-classes [--threshold X] CTest catalog.lab_shortlist_classes(_planted): per-class keep/drop (MG-1232)
// Exit 0 ok, 1 check failure, 2 usage, 3 I/O.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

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
    const fsys::path dir = root / "docs" / "lab" / "cycles";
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
    if (!writeFile(root / "docs" / "lab" / "promoted.json", promotedJson(all.value()).dump(1) + "\n")) return 3;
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

    // Isolation: promoted presets are data in docs/lab/promoted.json; it must equal the recomputed promotions.
    auto committed = readFile(root / "docs" / "lab" / "promoted.json");
    if (!committed) problems.push_back("docs/lab/promoted.json missing");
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
    if (auto fx = readFile(root / "docs" / "catalog" / "fixtures.json")) {
        auto j = Json::parse(*fx);
        if (!j) problems.push_back("docs/catalog/fixtures.json unreadable");
        else
            for (const auto& p : all.value()) {
                auto info = reg.info(p.strategy);
                if (!info) { problems.push_back("unknown promoted strategy " + p.strategy); continue; }
                auto out = reg.run(p.strategy, catalogFixtureInput(info.value()), RandomStream(kCatalogFixtureSeed));
                if (!out || catalogFingerprint(out.value()) != j.value()["fixtures"][p.strategy]["sha256"].asString())
                    problems.push_back("catalog fixture of " + p.strategy + " changed");
            }
    } else problems.push_back("docs/catalog/fixtures.json missing");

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
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown command\n");
    return 2;
}
