// midigenesis nollm (MG-3674, owner decision 209): generate | run. The no-LLM conformance companion's file side:
// the generator and runner live in mg_core (src/mgl/nollm.cpp); this file checks the folders, reads and writes files.
// Exit codes: 0 ok, 2 usage, 3 I/O, 5 refusal. Contract: specs/3674-mg-3674-nollm-companion/contracts/nollm.md.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/nollm.h"
#include "midigenesis/orchestration/nollm_records.h"
#include "option_table.h"
#include "command_usage.h"

using namespace mg;

std::string runningProgramSha256();  // factory_post_cli.cpp
namespace fs = std::filesystem;

void writeNollmUsage(std::ostream& os) {
    os << "usage:\n"
                 "  midigenesis nollm generate --seed S --count N --out DIR [--class mixed|take-bounds]\n"
                 "  midigenesis nollm run FIXTURES --outcomes-sha256 H --out DIR\n";
}

namespace {

int nollmUsage() {
    writeNollmUsage(std::cerr);
    return 2;
}

int nollmFail(int code, const std::string& id, const std::string& msg) {
    std::cerr << "error: [" << id << "] " << msg << "\n";
    return code;
}

// Decision 208: the companion never writes into MidiGenesis-out. The folder must be absent or empty.
int checkOut(const std::string& out) {
    for (const auto& part : fs::path(out).lexically_normal())
        if (part.string() == "MidiGenesis-out") return nollmFail(5, "nollm.out_repo", "the output folder may not lie inside MidiGenesis-out");
    std::error_code ec;
    if (fs::exists(out, ec) && (!fs::is_directory(out, ec) || !fs::is_empty(out, ec)))
        return nollmFail(5, "nollm.out_not_empty", out + " exists and is not empty; nothing is overwritten");
    return 0;
}

int writeAll(const std::string& out, const std::vector<std::pair<std::string, std::string>>& files) {
    for (const auto& [rel, bytes] : files) {
        const fs::path p = fs::path(out) / rel;
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        auto st = midi::writeFileAtomic(p.string(), std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
        if (!st) return nollmFail(3, "io.write", st.error().message);
    }
    return 0;
}

bool readFile(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

int cmdGenerate(const cli::ParsedOptions& o) {
    if (!o.positional.empty() || !o.values.count("seed") || !o.values.count("count") || !o.values.count("out")) return nollmUsage();
    const std::string& s = o.values.at("seed");
    std::uint64_t seed = 0;
    try {
        std::size_t used = 0;
        if (s.empty() || s.find_first_not_of("0123456789") != std::string::npos) throw 0;
        seed = std::stoull(s, &used);
    } catch (...) {
        return nollmFail(2, "cli.usage", "--seed must be an unsigned 64-bit number");
    }
    int count = 0;
    try {
        std::size_t used = 0;
        count = std::stoi(o.values.at("count"), &used);
        if (used != o.values.at("count").size()) throw 0;
    } catch (...) {
        return nollmFail(2, "cli.usage", "--count must be a whole number");
    }
    const std::string out = o.values.at("out");
    const std::string cls = o.values.count("class") ? o.values.at("class") : "mixed";
    if (cls != "mixed" && cls != "take-bounds") return nollmFail(2, "cli.usage", "--class is mixed or take-bounds");
    auto set = cls == "mixed" ? chart::nollm::generateFixtures(seed, count) : chart::nollm::generateTakeBounds(seed, count);
    if (!set) return nollmFail(5, set.error().code, set.error().message);
    if (const int rc = checkOut(out)) return rc;
    const std::string manifest = set.value().manifest.dump(2) + "\n";
    std::vector<std::pair<std::string, std::string>> files;
    for (const auto& c : set.value().charts) files.emplace_back(c.file, c.text);
    files.emplace_back("manifest.json", manifest);
    if (const int rc = writeAll(out, files)) return rc;
    std::cout << "generated " << count << " charts sha256 " << sha256Hex(manifest) << "\n";
    return 0;
}

int cmdRun(const cli::ParsedOptions& o) {
    if (o.positional.size() != 1 || !o.values.count("out")) return nollmUsage();
    const std::string hash = o.values.count("outcomes-sha256") ? o.values.at("outcomes-sha256") : "";
    const fs::path dir = o.positional[0];
    const std::string out = o.values.at("out");
    std::string text;
    if (!readFile(dir / "manifest.json", text)) return nollmFail(5, "nollm.manifest", "cannot read " + (dir / "manifest.json").string());
    const auto manifest = Json::parse(text);
    if (!manifest) return nollmFail(5, "nollm.manifest", manifest.error().message);
    std::map<std::string, std::string> charts;
    if (manifest.value()["charts"].isArray())
        for (const auto& c : manifest.value()["charts"].asArray()) {
            const std::string file = c["file"].asString();
            if (file.empty() || fs::path(file).filename().string() != file) return nollmFail(5, "nollm.manifest", "a chart file name is not a plain name");
            std::string bytes;
            if (readFile(dir / file, bytes)) charts[file] = bytes;
        }
    auto run = chart::nollm::runFixtures(manifest.value(), charts, hash, sha256Hex(text), "midigenesis " MIDIGENESIS_VERSION);
    if (!run) return nollmFail(5, run.error().code, run.error().message);
    if (const int rc = checkOut(out)) return rc;
    auto files = run.value().files;
    const std::string record = run.value().run.dump(2) + "\n";
    files.emplace_back("run.json", record);
    if (const int rc = writeAll(out, files)) return rc;
    // Amendment 002: one mg.factory.song/2 conformance record per fixture under songs/, beside the unchanged outputs.
    orch::nollm::RecordsInput ri;
    ri.outDir = out;
    ri.manifest = manifest.value();
    ri.manifestSha256 = sha256Hex(text);
    ri.run = run.value().run;
    ri.runSha256 = sha256Hex(record);
    ri.charts = charts;
    for (const auto& [rel, bytes] : run.value().files) ri.files[rel] = bytes;
    ri.binarySha256 = runningProgramSha256();
    ri.engine = "midigenesis " MIDIGENESIS_VERSION;
    auto recs = orch::nollm::writeRecords(ri);
    if (!recs) return nollmFail(3, recs.error().code, recs.error().message);
    std::cout << "recorded " << recs.value() << " songs under songs/\n";
    std::cout << "ran " << run.value().run["rows"].size() << " charts sha256 " << sha256Hex(record) << "\n";
    return 0;
}

}  // namespace

int runNollmCommand(int argc, char** argv) {
    if (argc < 3) return nollmUsage();
    const std::string sub = argv[2];
    std::vector<std::string> args(argv, argv + argc);
    cli::OptionTable t;
    if (sub == "generate") t.valued = {"seed", "count", "out", "class"};
    else if (sub == "run") t.valued = {"outcomes-sha256", "out"};
    else return nollmUsage();
    const auto o = cli::parseOptions(args, 3, t, "nollm " + sub);
    if (o.help) return nollmUsage();
    if (!o.error.empty()) return nollmFail(2, "cli.usage", o.error);
    return sub == "generate" ? cmdGenerate(o) : cmdRun(o);
}
