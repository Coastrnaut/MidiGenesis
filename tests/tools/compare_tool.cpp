// MG-286 comparative benchmark tool (links mg_core only, no Qt, no network).
//   compare_tool run [--repo DIR] [--prompts N] [--seeds 2026,7,99] [--budget 24] [--resamples 10000]
//                    [--out FILE] [--timing FILE]
//       runs the offline arms on docs/lab/engineering/protocol/prompts/tuning.json (development mode: a holdout set is refused)
//   compare_tool check REPO
//       rebuilds tests/regression/benchmarks/round2-comparative-tuning.json from its own cells, recomputes every comparison and
//       regenerates sample cells exactly; exit 1 on any difference
//   compare_tool merge-real [--repo DIR] --cells A.jsonl,B.jsonl [--meta META.json] [--out FILE]
//       adds real-model cells (written by tests/tools/real_validation bench) to the committed offline report and
//       recomputes every comparison (exploratory real-model comparisons included); no generation, no provider call
//   compare_tool final-evaluation PROMPTS.json --confirm-sealed-run [--repo DIR] [--out FILE]
//       OWNER-RUN ONLY: the sealed holdout evaluation. Refuses unless the file's hash equals the holdout commitment
//       of the frozen preregistration. Never run by tests or in development.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/evolution/comparative_benchmark.h"

namespace {
namespace fs = std::filesystem;
bool readFile(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::stringstream ss; ss << in.rdbuf();
    out = ss.str();
    return true;
}
bool writeFile(const fs::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary);
    out << s;
    return static_cast<bool>(out);
}
int usage() {
    std::fprintf(stderr, "usage: compare_tool run [...] | check REPO | final-evaluation PROMPTS.json --confirm-sealed-run [...]\n");
    return 2;
}
std::vector<std::uint64_t> parseSeeds(const std::string& s) {
    std::vector<std::uint64_t> v;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) if (!item.empty()) v.push_back(std::strtoull(item.c_str(), nullptr, 10));
    return v;
}
void printSummary(const mg::bench::BenchReport& r) {
    std::printf("cells: %zu\n", r.cells.size());
    for (const auto& c : r.comparisons)
        if (c.run)
            std::printf("%-9s %-3s pairs %2d excl %d  mean diff %+.4f  r %+.3f [%+.3f, %+.3f]  p %.4g  %s\n", c.comparison.c_str(), c.outcome.c_str(), c.pairs,
                        c.excluded, c.meanDifference, c.r, c.ci.low, c.ci.high, c.test.pTwoSided,
                        c.primary ? (c.holmRejected ? "holm: rejected" : "holm: not rejected") : "secondary (exploratory)");
        else
            std::printf("%-9s %-3s not run: %s\n", c.comparison.c_str(), c.outcome.c_str(), c.note.c_str());
}
}  // namespace

MG_TEST_MAIN_ARGS(compare_tool, int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string cmd = argv[1];
    if (cmd == "run" || cmd == "final-evaluation") {
        mg::bench::BenchConfig cfg;
        fs::path repo = ".", out, timing, promptFile;
        bool confirmed = false;
        int i = 2;
        if (cmd == "final-evaluation") {
            if (argc < 3) return usage();
            promptFile = argv[2];
            i = 3;
        }
        for (; i < argc; ++i) {
            const std::string k = argv[i];
            auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : std::string(); };
            if (k == "--repo") repo = next();
            else if (k == "--prompts") cfg.maxPrompts = std::atoi(next().c_str());
            else if (k == "--seeds") cfg.seeds = parseSeeds(next());
            else if (k == "--arms") { cfg.arms.clear(); std::stringstream ss(next()); std::string a; while (std::getline(ss, a, ',')) if (!a.empty()) cfg.arms.push_back(a); }
            else if (k == "--budget") cfg.critiqueBudget = std::atoi(next().c_str());
            else if (k == "--resamples") cfg.resamples = std::atoi(next().c_str());
            else if (k == "--out") out = next();
            else if (k == "--timing") timing = next();
            else if (k == "--confirm-sealed-run") confirmed = true;
            else return usage();
        }
        std::string text, expected;
        mg::bench::PromptMode mode = mg::bench::PromptMode::Development;
        if (cmd == "final-evaluation") {
            if (!confirmed) {
                std::fprintf(stderr, "REFUSED: the final evaluation opens the sealed holdout; it is owner-run and needs --confirm-sealed-run\n");
                return 1;
            }
            std::string pre;
            if (!readFile(repo / "docs" / "lab" / "engineering" / "protocol" / "preregistration-v1.json", pre)) { std::fprintf(stderr, "cannot read preregistration\n"); return 2; }
            auto pj = mg::Json::parse(pre);
            if (!pj) return 2;
            expected = pj.value()["holdout_sha256"].asString();
            mode = mg::bench::PromptMode::FinalEvaluation;
        } else {
            promptFile = repo / "docs" / "lab" / "engineering" / "protocol" / "prompts" / "tuning.json";
        }
        if (!readFile(promptFile, text)) { std::fprintf(stderr, "cannot read prompts\n"); return 2; }
        auto set = mg::bench::loadPromptSet(text, expected, mode);
        if (!set) { std::fprintf(stderr, "REFUSED %s: %s\n", set.error().code.c_str(), set.error().message.c_str()); return 1; }
        auto rep = mg::bench::runBenchmark(set.value(), cfg);
        if (!rep) { std::fprintf(stderr, "%s: %s\n", rep.error().code.c_str(), rep.error().message.c_str()); return 1; }
        printSummary(rep.value());
        if (!out.empty() && !writeFile(out, mg::bench::reportToJson(rep.value()).dump(1) + "\n")) return 2;
        if (!timing.empty() && !writeFile(timing, mg::bench::timingToJson(rep.value()).dump(1) + "\n")) return 2;
        return 0;
    }
    if (cmd == "merge-real") {
        // Combines the committed offline tuning report with real-model cells (JSON lines written by
        // tests/tools/real_validation bench) and recomputes every comparison. No generation, no provider call.
        fs::path repo = ".", out, meta;
        std::vector<fs::path> cellFiles;
        for (int i = 2; i < argc; ++i) {
            const std::string k = argv[i];
            auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : std::string(); };
            if (k == "--repo") repo = next();
            else if (k == "--out") out = next();
            else if (k == "--meta") meta = next();
            else if (k == "--cells") { std::stringstream ss(next()); std::string f; while (std::getline(ss, f, ',')) if (!f.empty()) cellFiles.emplace_back(f); }
            else return usage();
        }
        std::string text;
        if (!readFile(repo / "tests" / "regression" / "benchmarks" / "round2-comparative-tuning.json", text)) { std::fprintf(stderr, "cannot read report\n"); return 2; }
        auto j = mg::Json::parse(text);
        if (!j) return 1;
        mg::Json report = j.value();
        mg::JsonArray cells = report["cells"].asArray();
        int added = 0, uncertain = 0;
        for (const auto& f : cellFiles) {
            std::string lines;
            if (!readFile(f, lines)) { std::fprintf(stderr, "cannot read %s\n", f.string().c_str()); return 2; }
            std::stringstream ss(lines);
            std::string line;
            while (std::getline(ss, line)) {
                if (line.find_first_not_of(" \r\n\t") == std::string::npos) continue;
                auto c = mg::Json::parse(line);
                if (!c || !c.value()["real"].asBool()) { std::fprintf(stderr, "not a real-model cell line in %s\n", f.string().c_str()); return 1; }
                // a request whose outcome was unknown (process stopped while it was in flight) was never resent: not a
                // model outcome, so the cell is left out of the report (counted here and in the run notes)
                if (c.value()["error"].asString() == "real.uncertain") { ++uncertain; continue; }
                mg::Json cell = mg::Json::object();
                for (const auto& [key, value] : c.value().asObject())
                    if (key != "millis") cell[key] = value;
                cells.push_back(cell);
                ++added;
            }
        }
        report["cells"] = mg::Json(cells);
        if (!meta.empty()) {
            std::string m;
            if (!readFile(meta, m)) return 2;
            auto mj = mg::Json::parse(m);
            if (!mj || !mj.value().isObject()) { std::fprintf(stderr, "meta is not a JSON object\n"); return 1; }
            report["real_run"] = mj.value();
        }
        auto rep = mg::bench::reportFromJson(report);
        if (!rep) { std::fprintf(stderr, "%s: %s\n", rep.error().code.c_str(), rep.error().message.c_str()); return 1; }
        std::printf("real-model cells added: %d (left out: %d with an unknown request outcome)\n", added, uncertain);
        printSummary(rep.value());
        if (!out.empty() && !writeFile(out, mg::bench::reportToJson(rep.value()).dump(1) + "\n")) return 2;
        return 0;
    }
    if (cmd == "check") {
        if (argc < 3) return usage();
        const fs::path repo = argv[2];
        std::string text, prompts;
        if (!readFile(repo / "tests" / "regression" / "benchmarks" / "round2-comparative-tuning.json", text)) { std::fprintf(stderr, "cannot read report\n"); return 2; }
        auto j = mg::Json::parse(text);
        if (!j) { std::fprintf(stderr, "report is not JSON\n"); return 1; }
        auto rep = mg::bench::reportFromJson(j.value());
        if (!rep) { std::fprintf(stderr, "%s: %s\n", rep.error().code.c_str(), rep.error().message.c_str()); return 1; }
        if (mg::bench::reportToJson(rep.value()).dump() != j.value().dump()) {
            std::fprintf(stderr, "MISMATCH: recomputed comparisons differ from the committed report\n");
            return 1;
        }
        if (!readFile(repo / "docs" / "lab" / "engineering" / "protocol" / "prompts" / "tuning.json", prompts)) return 2;
        auto set = mg::bench::loadPromptSet(prompts, rep.value().promptSha256, mg::bench::PromptMode::Development);
        if (!set) { std::fprintf(stderr, "%s: %s\n", set.error().code.c_str(), set.error().message.c_str()); return 1; }
        // regenerate sample cells exactly: first, middle and last prompt, every arm, first seed
        // MG-1108: cells moved by a recorded engine version change (engine-version-changes.json) are accepted only when
        // the committed cell equals the recorded old hash and the regenerated cell equals the recorded new cell; the
        // committed report is never edited.
        mg::Json changes = mg::Json::object();
        {
            std::string ct;
            if (readFile(repo / "tests" / "regression" / "benchmarks" / "engine-version-changes.json", ct))
                if (auto cj = mg::Json::parse(ct)) changes = cj.value();
        }
        auto cellJson = [](const mg::bench::Cell& c) {
            mg::Json o = mg::Json::object();
            mg::Json out = mg::Json::object();
            for (const auto& [k, v] : c.outcomes) out[k] = v ? mg::Json(*v) : mg::Json();
            o["midi_sha256"] = c.midiSha256;
            o["outcomes"] = out;
            o["evaluations"] = c.evaluations;
            return o;
        };
        int regenerated = 0, mismatches = 0, recordedCells = 0;
        const auto& ps = set.value().prompts;
        auto config = rep.value().config;
        config.themeBelowEntryEnergy = true;  // the committed report was made before MG-3844
        const std::size_t picks[] = {0, ps.size() / 2, ps.size() - 1};
        for (std::size_t pi : picks) {
            if (rep.value().config.maxPrompts > 0 && pi >= static_cast<std::size_t>(rep.value().config.maxPrompts)) continue;
            for (const auto& arm : mg::bench::offlineArms()) {
                const auto seed = rep.value().config.seeds.front();
                mg::bench::Cell fresh;
                (void)mg::bench::generateArm(arm, ps[pi], seed, config, &fresh);
                for (const auto& c : rep.value().cells)
                    if (c.arm == arm && c.promptId == ps[pi].id && c.seed == seed) {
                        ++regenerated;
                        if (c.midiSha256 != fresh.midiSha256 || c.outcomes != fresh.outcomes || c.evaluations != fresh.evaluations) {
                            std::string id;
                            for (const auto& ch : changes["changes"].asArray())
                                for (const auto& rc : ch["comparative_cells"].asArray())
                                    if (rc["arm"].asString() == arm && rc["prompt"].asString() == ps[pi].id && rc["seed"].asInt() == static_cast<std::int64_t>(seed) &&
                                        rc["old_midi_sha256"].asString() == c.midiSha256 && rc["new"].dump() == cellJson(fresh).dump())
                                        id = ch["id"].asString();
                            if (!id.empty()) {
                                ++recordedCells;
                                std::printf("CHANGED cell %s %s %llu (%s)\n", arm.c_str(), ps[pi].id.c_str(), static_cast<unsigned long long>(seed), id.c_str());
                                continue;
                            }
                            ++mismatches;
                            std::fprintf(stderr, "MISMATCH cell %s %s %llu: committed %s, now %s\n", arm.c_str(), ps[pi].id.c_str(),
                                         static_cast<unsigned long long>(seed), c.midiSha256.c_str(), cellJson(fresh).dump().c_str());
                        }
                    }
            }
        }
        std::printf("comparative report: %zu cells, comparisons recomputed, %d cells regenerated, %d mismatches\n", rep.value().cells.size(), regenerated,
                    mismatches);
        if (recordedCells) std::printf("%d cell(s) moved by recorded engine version changes\n", recordedCells);
        return mismatches || regenerated == 0 ? 1 : 0;
    }
    return usage();
}
