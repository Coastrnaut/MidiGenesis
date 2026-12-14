// research.r6_e13_loader_parity (MG-778, R6-046, User Story 2): E13's table counts equal the corpus loader's source
// census, a dropped record is named (the falsifier), and the E13 code opens no file: every record comes from the loader.
// Converted to C++ by MG-974 (the platform plan HC; was test_e13_loader_parity.py). Subject: the migrated E13 (MG-947) through the
// repository runner, and `mg_evidence entry analyze --entry E13` on copies of the run folder, as subprocesses (T4). The
// old in-process classify/parity calls become a planted recorded `studio corpus read` reply (one cap-hit call record
// dropped, its listing sha256 updated) analysed by mg_evidence, as MG-947's equivalence test plants it.
// Usage: mg_core_tests e13_loader_parity_check --python PY --studio-core EXE --cmake EXE --repo REPO --work DIR
//        [--midigenesis EXE]
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_e13_loader_parity.assertion-map.md
#include "e13_corpus_fixture.h"
#include "files.h"
#include "mg_test_main.h"
#include "r6_test_util.h"
#include "report.h"

#include <cstdio>
#include <exception>
#include <functional>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;
using r6t::at;
using r6t::contains;
using r6t::strOf;

const char* const kIndex = "recorded/index.jsonl";

struct Args {
    e13::Tools tools;
    std::string cmake;
    fs::path work;
};

bool parseArgs(int argc, char** argv, Args& a) {
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string k = argv[i], v = argv[i + 1];
        if (k == "--python") {
            a.tools.python = v;
        } else if (k == "--studio-core") {
            a.tools.devBin = fs::absolute(r6t::u8path(v)).parent_path();
        } else if (k == "--cmake") {
            a.cmake = v;
        } else if (k == "--repo") {
            a.tools.repo = fs::absolute(r6t::u8path(v));
        } else if (k == "--work") {
            a.work = fs::absolute(r6t::u8path(v));
        } else if (k != "--midigenesis") {
            return false;
        }
    }
    return !a.tools.python.empty() && !a.cmake.empty() && !a.tools.repo.empty() && !a.work.empty() && !a.tools.devBin.empty();
}

std::vector<JsonValue> readLines(const fs::path& p) {
    std::vector<JsonValue> out;
    std::istringstream in(r6t::readFile(p));
    std::string l;
    while (std::getline(in, l)) {
        if (auto v = r6t::parse(l)) {
            out.push_back(*v);
        }
    }
    return out;
}

// A copy of the run folder with mutate applied, analysed by `mg_evidence entry analyze --entry E13 --mode dry`.
r6t::Studio analyzeCopy(const Args& a, const fs::path& run, const fs::path& root, const fs::path& dst,
                        const std::function<void(const fs::path&)>& mutate) {
    r6t::removeTree(dst);
    fs::create_directories(dst.parent_path());
    fs::copy(run, dst, fs::copy_options::recursive);
    mutate(dst);
    r6t::Studio s;
    fs::path exe = a.tools.devBin / "mg_evidence.exe";  // the platform executable suffix, when the build has one
    if (!r6t::isFile(exe)) {
        exe = a.tools.devBin / "mg_evidence";
    }
    s.proc = r6t::run(r6t::text(exe), {"entry", "analyze", "--entry", "E13", "--run", r6t::text(dst),
                                                                   "--mode", "dry", "--root", r6t::text(root), "--json"});
    s.envelope = r6t::parse(s.proc.out);
    return s;
}

// The C++ form of file_reads(): calls that read the file system directly (corpus.load excepted) and any .autonomy text.
std::vector<std::string> fileReads(const std::string& source) {
    static const std::regex call(
        R"((^|[^A-Za-z0-9_])((corpus)\.)?(open|read_text|read_bytes|write_text|write_bytes|glob|rglob|iterdir|listdir|walk|scandir|load|loads_file)\s*\()");
    std::vector<std::string> out;
    std::istringstream in(source);
    std::string l;
    int no = 0;
    while (std::getline(in, l)) {
        ++no;
        for (auto it = std::sregex_iterator(l.begin(), l.end(), call); it != std::sregex_iterator(); ++it) {
            if ((*it)[3].matched && (*it)[4].str() == "load") {
                continue;
            }
            out.push_back("line " + std::to_string(no) + ": " + (*it)[4].str() + "()");
        }
        if (contains(l, ".autonomy")) {
            out.push_back("line " + std::to_string(no) + ": names .autonomy");
        }
    }
    return out;
}

std::vector<std::string> singleReader(const Args& a, const fs::path& root, const fs::path& work) {
    const r6t::Proc p = r6t::run(a.cmake, {"-DROOT=" + r6t::text(root), "-DWORK=" + r6t::text(work), "-P",
                                           r6t::text(a.tools.repo / "tests/governance/portability/corpus_single_reader_test.cmake")});
    std::vector<std::string> out;
    std::istringstream in(p.out + "\n" + p.err);
    std::string line;
    const std::string tail = " names the recorded corpus sources";
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.rfind("FAIL ", 0) == 0 && contains(line, tail)) {
            out.push_back(line.substr(5, line.find(tail) - 5));
        }
    }
    return out;
}

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) {
        s += x + "; ";
    }
    return s;
}

int body(const Args& a) {
    mgh::Report c("r6_e13_loader_parity");
    {
        const e13::Root p(a.tools, a.work / "design", e13::plantFiles(true, true, ""));
        std::optional<JsonValue> res;
        const r6t::Proc r = p.run(true, res);
        const JsonValue* par = res ? at(&*res, "census_parity") : nullptr;
        c.check(r6t::isTrue(at(par, "ok")) && r6t::sameJson(at(par, "differences"), "[]"), "LP-001",
                "AC1 parity ok: " + p.freezeMessage() + r.out + r.err);
        std::string want = "{";
        bool first = true;
        for (const auto& [sid, kinds] : e13::sources()) {
            want += std::string(first ? "" : ", ") + "\"" + sid + "\": {";
            first = false;
            bool f2 = true;
            for (const auto& [kind, cnt] : kinds) {
                want += std::string(f2 ? "" : ", ") + "\"" + kind + "\": [" + std::to_string(cnt) + ", " + std::to_string(cnt) + "]";
                f2 = false;
            }
            want += "}";
        }
        want += "}";
        c.check(r6t::sameJson(at(par, "by_source"), want), "LP-002", "AC1 per-source counts equal the census");

        // AC2: the loader's own records are in parity; a classification that drops one record is named, contrary.
        const fs::path run = p.out();
        const auto unchanged = analyzeCopy(a, run, p.root(), a.work / "p" / "unchanged", [](const fs::path&) {});
        const JsonValue* ur = at(at(unchanged.result(), "result"), "census_parity");
        c.check(unchanged.proc.code == 0 && r6t::isTrue(at(ur, "ok")), "LP-003",
                "the loader's own records are in parity: " + unchanged.proc.out.substr(0, 400));
        std::string goneSource;
        const auto dropped = analyzeCopy(a, run, p.root(), a.work / "p" / "dropped", [&](const fs::path& d) {
            std::vector<JsonValue> rows = readLines(d / kIndex);
            for (auto& row : rows) {
                if (strOf(at(at(&row, "argv"), std::size_t{3})) != "read") {
                    continue;
                }
                const fs::path file = d / r6t::u8path(strOf(at(&row, "path")));
                auto env = r6t::parse(r6t::readFile(file));
                if (!env) {
                    continue;
                }
                auto& recs = env->members["result"].members["records"].items;
                for (std::size_t i = 0; i < recs.size(); ++i) {
                    if (r6t::isStr(at(&recs[i], "kind"), "call") && r6t::sameJson(at(&recs[i], "stop_reasons"), R"(["max_tokens"])")) {
                        goneSource = strOf(at(&recs[i], "source"));
                        recs.erase(recs.begin() + static_cast<std::ptrdiff_t>(i));
                        break;
                    }
                }
                const std::string data = r6t::pyDumps(*env);
                r6t::writeFile(file, data);
                row.members["sha256"] = r6t::str(mgh::sha256Hex(data));
            }
            std::string listing;
            for (const auto& row : rows) {
                listing += r6t::pyDumps(row) + "\n";
            }
            r6t::writeFile(d / kIndex, listing);
        });
        const JsonValue* dr = at(dropped.result(), "result");
        const long long calls = e13::sources().count(goneSource) ? e13::sources().at(goneSource).at("call") : -1;
        c.check(dropped.proc.code == 0 &&
                    r6t::sameJson(at(at(dr, "census_parity"), "differences"),
                                  "[{\"source\": \"" + goneSource + "\", \"kind\": \"call\", \"table\": " + std::to_string(calls - 1) +
                                      ", \"census\": " + std::to_string(calls) + "}]"),
                "LP-004", "AC2 a dropped cap hit is named: " + dropped.proc.out.substr(0, 600));
        c.check(r6t::isStr(at(dr, "outcome"), "contrary") && contains(strOf(at(dr, "reason")), "parity"), "LP-005",
                "AC2 contrary: " + strOf(at(dr, "reason")));
    }

    // AC3: the E13 code reads no file itself; a planted read is detected.
    const fs::path dir = a.tools.repo / "scripts/experiments/e13";
    std::vector<std::string> found;
    int scanned = 0;
    for (const auto& rel : r6t::filesUnder(dir)) {
        if (rel.find('/') == std::string::npos && rel.size() > 3 && rel.compare(rel.size() - 3, 3, ".py") == 0) {
            ++scanned;
            for (const auto& f : fileReads(r6t::readFile(dir / rel))) {
                found.push_back(rel + " " + f);
            }
        }
    }
    c.check(scanned > 0 && found.empty(), "LP-006", "AC3 E13 code opens no file: " + join(found));
    const std::string analysis = r6t::readFile(dir / "analysis.py");
    c.check(contains(analysis, "import corpus"), "LP-007", "AC3 E13 reads records through the loader");
    const std::string planted = analysis + "\n\ndef sneaky(p):\n    return open(p).read()\n\nX = '" + std::string(".autonomy/") +
                                "evidence/MG-286'\n";
    const auto reads = fileReads(planted);
    c.check(reads.size() == 2, "LP-008", "AC3 planted reads detected: " + join(reads));
    const fs::path proot = a.work / "scan-root";
    r6t::removeTree(proot);
    r6t::writeFile(proot / "scripts/experiments/e13/analysis.py", planted);
    c.check(singleReader(a, proot, a.work / "scan-plant") == std::vector<std::string>{"scripts/experiments/e13/analysis.py"}, "LP-009",
            "the loader's single-reader rule also flags the planted evidence path");
    const auto repoBad = singleReader(a, a.tools.repo, a.work / "scan-repo");
    c.check(repoBad.empty(), "LP-010", "repository: no scripts/experiments file names the evidence: " + join(repoBad));
    return c.finish();
}

}  // namespace

MG_TEST_MAIN_ARGS(e13_loader_parity_check, int argc, char** argv) {
    Args a;
    if (!parseArgs(argc, argv, a)) {
        std::printf("usage: mg_core_tests e13_loader_parity_check --python PY --studio-core EXE --cmake EXE --repo REPO --work DIR\n");
        return 2;
    }
    try {
        const int rc = body(a);
        if (rc == 0) {
            r6t::removeTree(a.work);
        }
        return rc;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
