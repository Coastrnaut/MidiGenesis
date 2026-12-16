// MG-739 (R6-172) governance.r6_mgl_mine_diagnostics_redaction: a canary planted in a stage reason, a cell error or a P1
// row makes the taxonomy refuse naming the record and field, with no output written and the canary absent from stdout
// and stderr; the free message text of a diagnostic line never reaches the outputs; the committed real-data report and
// table hold no canary, no MGL plan line and no message text; the taxonomy code uses no network module.
// Converted to C++ by MG-974 (the platform plan HC; was test_mine_diagnostics_redaction.py). Subject: `midigenesis_studio_core
// studio corpus taxonomy` (MG-913) run as a subprocess. The network check reads the text of scripts/experiments/
// corpus.py (its import lines, the old module list) and of the `studio corpus` sources (network headers); it includes
// none of them. Exit 0 only when every check passes (the CTest has no pass pattern; the OK line is printed anyway).
// Usage: mg_core_tests mine_diagnostics_redaction_check STUDIO_EXE REPO_ROOT WORK_DIR
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_mine_diagnostics_redaction.assertion-map.md
#include "mg_test_main.h"
#include "r6_test_util.h"
#include "report.h"
#include "taxonomy_fixture.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <exception>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;
using r6t::at;
using r6t::contains;

// The old MGL_LINE regular expression, re.M: a line whose first non-space word is an MGL statement keyword.
bool hasMglLine(const std::string& body) {
    static const char* const kWords[] = {"MGL", "COMPOSITION", "TRACK", "SECTION", "THEME", "HARMONY", "KEY", "TEMPO", "METER"};
    std::istringstream in(body);
    std::string line;
    while (std::getline(in, line)) {
        std::size_t i = 0;
        while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i]))) {
            ++i;
        }
        for (const char* w : kWords) {
            const std::string word = w;
            if (line.compare(i, word.size(), word) == 0) {
                const std::size_t e = i + word.size();
                if (e >= line.size() || !(std::isalnum(static_cast<unsigned char>(line[e])) || line[e] == '_')) {
                    return true;
                }
            }
        }
    }
    return false;
}

// Top-level module names of the import statements of a Python source (import a.b, c / from x.y import z).
std::set<std::string> pythonImports(const std::string& source) {
    std::set<std::string> names;
    std::istringstream in(source);
    std::string line;
    const auto top = [](std::string s) {
        const auto b = s.find_first_not_of(" \t");
        s = b == std::string::npos ? std::string() : s.substr(b);
        const auto e = s.find_first_of(" \t.,;");
        return e == std::string::npos ? s : s.substr(0, e);
    };
    while (std::getline(in, line)) {
        const auto b = line.find_first_not_of(" \t");
        if (b == std::string::npos) {
            continue;
        }
        const std::string s = line.substr(b);
        if (s.rfind("import ", 0) == 0) {
            std::string rest = s.substr(7);
            std::size_t pos = 0;
            while (pos <= rest.size()) {
                const std::size_t comma = std::min(rest.find(',', pos), rest.size());
                const std::string n = top(rest.substr(pos, comma - pos));
                if (!n.empty()) {
                    names.insert(n);
                }
                pos = comma + 1;
            }
        } else if (s.rfind("from ", 0) == 0) {
            const std::string n = top(s.substr(5));
            if (!n.empty() && n[0] != '.') {
                names.insert(n);
            }
        }
    }
    return names;
}

int body(const std::string& exe, const fs::path& repo, const fs::path& work) {
    mgh::Report c("r6_mgl_mine_diagnostics_redaction");

    {  // test_canary_refused (US2-1, SC-003): one run per planted place
        const std::vector<std::vector<std::string>> where = {{"stage", "stage:MG-642:fixture:S1.turn1.refused", "reasons[0]"},
                                                             {"cell", "cell:MG-286:local-llm:P001:1", "error"},
                                                             {"p1", "p1:Q1", "plan"}};
        bool code = true, rid = true, field = true, hidden = true, nothing = true;
        std::string seen;
        for (const auto& w : where) {
            const fs::path tmp = r6t::freshDir(work, "canary-" + w[0]);
            const fs::path root = tax::makeRoot(tmp / "root", w[0]);
            const fs::path out = tmp / "out";
            std::error_code ec;
            fs::create_directories(out, ec);
            const r6t::Studio s = r6t::studio(exe, tax::args(root, {"--json-out", r6t::text(out / "t.json"), "--md", r6t::text(out / "t.md")}));
            const std::string text = s.proc.out + s.proc.err;
            code = code && !s.ok() && s.proc.code == 5;
            rid = rid && contains(text, w[1]);
            field = field && contains(text, w[2]);
            hidden = hidden && !contains(text, tax::kCanary);
            nothing = nothing && r6t::filesUnder(out).empty();
            seen += w[0] + ": exit " + std::to_string(s.proc.code) + " " + s.errorCode() + "; ";
        }
        c.check(code, "RD-001", "canary refused: " + seen);
        c.check(rid, "RD-002", "the refusal names the record");
        c.check(field, "RD-003", "the refusal names the field");
        c.check(hidden, "RD-004", "the canary is absent from stdout and stderr");
        c.check(nothing, "RD-005", "nothing written");
    }

    {  // test_no_free_text (US2-2)
        const fs::path tmp = r6t::freshDir(work, "clean");
        const fs::path root = tax::makeRoot(tmp / "root");
        const fs::path out = tmp / "out";
        std::error_code ec;
        fs::create_directories(out, ec);
        const r6t::Studio s = r6t::studio(exe, tax::args(root, {"--json-out", r6t::text(out / "t.json"), "--md", r6t::text(out / "t.md")}));
        c.check(s.ok() && s.proc.code == 0, "RD-006", "clean run: " + s.proc.err);
        bool noLeak = true, noMgl = true;
        for (const char* name : {"t.json", "t.md"}) {
            const std::string b = r6t::readFile(out / name);
            for (const char* leak : {tax::kFreeText, "unexpected Identifier", "RISE", "provider timeout", "unregistered planted code"}) {
                noLeak = noLeak && !contains(b, leak);
            }
            noMgl = noMgl && !hasMglLine(b);
        }
        c.check(noLeak, "RD-007", "no free message text in the outputs");
        c.check(noMgl, "RD-008", "no MGL plan line in the outputs");
        const auto d = r6t::parse(r6t::readFile(out / "t.json"));
        const JsonValue* codes = d ? at(&*d, "codes") : nullptr;
        const JsonValue* gate = nullptr;
        const JsonValue* dup = nullptr;
        if (codes != nullptr && codes->kind == JsonValue::Kind::Array) {
            for (const auto& r : codes->items) {
                if (r6t::isStr(at(&r, "code"), "lint.range.role_gate")) {
                    gate = &r;
                } else if (r6t::isStr(at(&r, "code"), "mgl.sem.duplicate_name")) {
                    dup = &r;
                }
            }
        }
        c.check(r6t::sameJson(at(gate, "locators"), R"(["31:1", "33:1"])"), "RD-009", "code and locator kept");
        c.check(r6t::sameJson(at(dup, "locators"), R"(["lines 9-11"])"), "RD-010", "P1 locator kept");
    }

    {  // test_committed_report_clean (US2-3)
        const fs::path report = repo / "tests/resources/generated/engineering/rounds/round6/mgl-error-taxonomy.md";
        const fs::path table = repo / "docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json";
        bool files = true, canary = true, mgl = true, leak = true;
        for (const fs::path& p : {report, table}) {
            files = files && r6t::isFile(p);
            const std::string b = r6t::readFile(p);
            for (const char* cc : {"MG739-CANARY-UNREDACTED", "sk-ant-"}) {  // corpus.py CANARIES, copied by hand
                canary = canary && !contains(b, cc);
            }
            mgl = mgl && !hasMglLine(b);
            for (const char* l : {"REGISTER", "(hint:", "unexpected Identifier", "leaves the range"}) {
                leak = leak && !contains(b, l);
            }
        }
        c.check(files, "RD-011", "the committed report and table exist");
        c.check(canary, "RD-012", "no canary in the committed report and table");
        c.check(mgl, "RD-013", "no MGL plan line in the committed report and table");
        c.check(leak, "RD-014", "no message text in the committed report and table");
    }

    {  // test_no_network_module (SC-005)
        const std::set<std::string> banned = {"socket", "urllib", "http", "ssl", "requests", "ftplib", "smtplib"};
        std::string hits;
        for (const auto& n : pythonImports(r6t::readFile(repo / "scripts/experiments/corpus.py"))) {
            if (banned.count(n)) {
                hits += "corpus.py imports " + n + "; ";
            }
        }
        for (const char* rel : {"src/cli/studio/studio_corpus.cpp", "src/analysis/corpus.cpp", "src/analysis/corpus_attributes.cpp",
                                "src/analysis/corpus_holdout.cpp", "src/analysis/corpus_taxonomy.cpp", "src/analysis/corpus_util.h",
                                "include/midigenesis/analysis/corpus.h"}) {
            const std::string b = r6t::readFile(repo / rel);
            const std::string kHash(1, '#');  // spelled apart so the include scanners skip this line
            for (const char* h : {"winsock", "ws2tcpip", "sys/socket.h", "netinet/", "QtNetwork", "QNetwork", "curl/", "httplib"}) {
                if (contains(b, kHash + "include <" + h) || contains(b, kHash + "include \"" + h)) {
                    hits += std::string(rel) + " includes " + h + "; ";
                }
            }
        }
        c.check(hits.empty(), "RD-015", "no network module: " + hits);
    }
    return c.finish();
}

}  // namespace

MG_TEST_MAIN_ARGS(mine_diagnostics_redaction_check, int argc, char** argv) {
    if (argc != 4) {
        std::printf("usage: mg_core_tests mine_diagnostics_redaction_check STUDIO_EXE REPO_ROOT WORK_DIR\n");
        return 2;
    }
    try {
        const fs::path work = r6t::u8path(argv[3]);
        const int rc = body(argv[1], r6t::u8path(argv[2]), work);
        if (rc == 0) {
            r6t::removeTree(work);
        }
        return rc;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\nr6_mgl_mine_diagnostics_redaction: FAILED\n", e.what());
        return 1;
    }
}
