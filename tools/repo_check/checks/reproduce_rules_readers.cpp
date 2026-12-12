// reproduce-rules-readers (CTest governance.r8_reproduce_rules_readers and its _selftest, MG-1115, Round 8 F43-D1): no
// engineering code opens the working-tree reproduction rules, so research may merge the file into its topic 3. Every line
// under src, include, tools, tests, cmake, scripts and .github that names the file is classified:
//   pin   one of the two constants that name the pinned git object (kPins below)
//   cite  a comment line, a data file (.json .tsv .csv .txt .md), or rule text ("<path> section 2a")
//   open  anything else, for example a path built or read by code: a defect
//   mg_repo_check reproduce-rules-readers [--root DIR]
// Reads only; starts no process. Exit 0 no defects, 1 defects.
#include <iostream>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

const std::string kName = std::string("reproduction-rules") + ".md";
const std::string kPath = "docs/lab/paper/v2/" + kName;
const std::vector<std::string> kRoots = {"src/", "include/", "tools/", "tests/", "cmake/", "scripts/", ".github/"};
const std::set<std::string> kPins = {"tools/evidence/reproduce_track.h", "tests/r6/r7/repro_harness.cpp"};
const std::set<std::string> kDataExt = {".json", ".tsv", ".csv", ".txt", ".md"};

bool commentLine(const std::string& line) {
    const std::string t = trim(line);
    return t.rfind("//", 0) == 0 || t.rfind("#", 0) == 0 || t.rfind("*", 0) == 0;
}

std::string classify(const std::string& file, const std::string& line) {
    const std::size_t full = line.find(kPath);
    const bool joined = line.find("/ \"" + kName + "\"") != std::string::npos;  // fs::path pieces
    if (full == std::string::npos && !joined) return "";
    const bool data = kDataExt.count(pathFromUtf8(file).extension().string()) > 0 && pathFromUtf8(file).filename() != "CMakeLists.txt";
    if (data || commentLine(line)) return "cite";
    if (full != std::string::npos && line.compare(full + kPath.size(), 9, " section ") == 0) return "cite";
    if (kPins.count(file) && line.find("= \"" + kPath + "\";") != std::string::npos) return "pin";
    return "open";
}

int run(const Context& ctx) {
    Reporter rep;
    int cites = 0, pins = 0;
    for (const auto& f : listFiles(ctx.root, ctx.files)) {
        bool searched = false;
        for (const auto& r : kRoots) searched = searched || f.rfind(r, 0) == 0;
        if (!searched) continue;
        const auto text = readText(ctx.root / pathFromUtf8(f));
        if (!text || text->find(kName) == std::string::npos) continue;
        int n = 0;
        for (const auto& line : splitLines(*text)) {
            ++n;
            const std::string kind = classify(f, line);
            if (kind == "cite") ++cites;
            if (kind == "pin") ++pins;
            if (kind == "cite" || kind == "pin") std::cout << kind << " " << f << ":" << n << "\n";
            if (kind == "open") rep.defect(f, n, "opens the working-tree " + kPath + " (read the pinned git object instead)");
        }
    }
    std::cout << "reproduce-rules-readers: " << pins << " pins, " << cites << " cite-only, " << rep.count() << " defects\n";
    return rep.finish();
}

void selfTest(Cases& c, const Context&) {
    TempTree t("rules_readers");
    const auto go = [&] {
        Context k;
        k.root = t.root();
        return runCaptured(&run, k);
    };
    t.write("tools/evidence/reproduce_track.h", "constexpr const char* kRules = \"" + kPath + "\";\n");
    t.write("tests/a/check.cpp", "// Tolerances: " + kPath + " section 2a.\nconst char* why = \"see " + kPath + " section 2\";\n");
    t.write("tests/fixtures/pins.json", "{\"rule\": \"" + kPath + "\"}\n");
    t.write("docs/runbook.md", "[rules](" + kName + ")\n");
    const Outcome clean = go();
    c.expect("pins-and-cites-pass", clean.exit == kExitOk && clean.contains("1 pins, 3 cite-only, 0 defects"));
    t.write("tools/x/reader.cpp", "\nauto s = readText(root / \"" + kPath + "\");\n");
    c.expect("open-path-fails", go().contains("DEFECT tools/x/reader.cpp:2 opens the working-tree"));
    t.write("tools/x/reader.cpp", "auto s = readText(root / \"docs\" / \"" + kName + "\");\n");
    const Outcome joined = go();
    c.expect("joined-path-fails", joined.exit == kExitDefects && joined.contains("DEFECT tools/x/reader.cpp:1"));
}

}  // namespace

MG_REPO_CHECK(reproduce_rules_readers, "reproduce-rules-readers",
              "MG-1115: the reproduction rules are read from the pinned git object, never from the working tree", run, selfTest);

}  // namespace mg::repo_check
