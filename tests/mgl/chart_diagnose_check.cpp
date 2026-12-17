// MG-3620 step 1: reader diagnostics. Argument 1 is the fixture root (tests/fixtures). Cases:
//   - every fire fixture of chart_diag/expected.tsv yields exactly its MG-3620 findings (code, line, severity), every
//     no-fire fixture none; messages start with "line N: " and say what to write; JSON carries code and severity;
//     diagnosticLine is "<severity> <code>: line N: ..."; warnings leave a chart accepted; an MG-3620 error replaces the
//     generic reading error of its line;
//   - the MIDI golden: compiling every repository chart fixture (chart_diag/midi-golden.tsv) gives the recorded SHA-256
//     of the bytes midi-export wrote before MG-3620, and refused rows are still refused.
// Reads only. No provider, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

#define CK(x) do { if (!(x)) { std::printf("chart_diagnose_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::vector<std::vector<std::string>> rows(const fs::path& p) {
    std::vector<std::vector<std::string>> out;
    std::istringstream in(slurp(p));
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> cols;
        std::string cell;
        std::istringstream ls(line);
        while (std::getline(ls, cell, '\t')) cols.push_back(cell);
        out.push_back(cols);
    }
    return out;
}

const std::set<std::string> kCodes = {"chart.control.outside", "chart.control.ramp_past_end", "chart.velocity.not_carried",
                                      "chart.velocity.rest_only", "chart.mark.short_ignored", "chart.number.plus_sign",
                                      "chart.dialect.funk_only"};

bool instructs(const std::string& m) {
    for (const char* w : {"Write ", "write ", "Move ", "Put ", "start each", "Shorten ", "set len="})
        if (m.find(w) != std::string::npos) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_diagnose_check, int argc, char** argv) {
    CK(argc >= 2);
    const fs::path root = argv[1];
    int fires = 0, cleans = 0;
    for (const auto& r : rows(root / "chart_diag" / "expected.tsv")) {
        CK(r.size() == 3);
        const auto dialect = dialectFromName(r[1]);
        CK(dialect.has_value());
        const std::string text = slurp(root / "chart_diag" / r[0]);
        CK(!text.empty());
        const ChartCheck c = checkChart(text, *dialect);
        std::multiset<std::string> got, want;
        bool wantError = false;
        for (const auto& f : c.findings) {
            if (!kCodes.count(f.code)) continue;
            got.insert(f.code + "@" + std::to_string(f.span.line) + ":" + severityName(f.severity));
            const std::string prefix = "line " + std::to_string(f.span.line) + ": ";
            CK(f.message.rfind(prefix, 0) == 0);
            CK(instructs(f.message));
            CK(diagnosticLine(f) == std::string(severityName(f.severity)) + " " + f.code + ": " + f.message);
            // an MG-3620 error stands in place of the generic reading error of its line
            for (const auto& g : c.findings)
                CK(!(g.span.line == f.span.line && f.severity == Severity::Error &&
                     (g.code == "chart.syntax.grid_char" || g.code == "chart.syntax.note" || g.code == "chart.syntax.number")));
        }
        if (r[2] != "-") {
            std::istringstream ws(r[2]);
            std::string one;
            while (std::getline(ws, one, ',')) {
                want.insert(one);
                wantError = wantError || one.find(":error") != std::string::npos;
            }
        }
        if (got != want) std::printf("chart_diagnose_check: %s findings differ (got %zu, want %zu)\n", r[0].c_str(), got.size(), want.size());
        CK(got == want);
        CK(c.accepted == !wantError);  // warnings never refuse; the errors are on lines the reader refused before
        const Json j = checkJson(c);
        CK(j["rules"].asString() == kCheckRules);
        for (const Json& f : j["findings"].asArray()) {
            if (!kCodes.count(f["code"].asString())) continue;
            const std::string sev = f["severity"].asString();
            CK(sev == "warning" || sev == "error");
        }
        ++(want.empty() ? cleans : fires);
    }
    CK(fires >= 14 && cleans >= 10);
    int golden = 0;
    for (const auto& r : rows(root / "chart_diag" / "midi-golden.tsv")) {
        CK(r.size() == 3);
        const auto dialect = dialectFromName(r[1]);
        CK(dialect.has_value());
        ExpandOptions o;
        o.credit = "MG Chart";  // midi-export's credit for a standalone chart
        auto out = compileChart(slurp(root / r[0]), *dialect, o);
        CK(out.ok());
        bool refused = false;
        for (const auto& p : out.value().doc.problems) refused = refused || p.severity == Severity::Error;
        if (r[2] == "refused") {
            CK(refused);
        } else {
            CK(!refused);
            const std::string sha = sha256Hex(out.value().smf);
            if (sha != r[2]) std::printf("chart_diagnose_check: MIDI of %s changed: %s\n", r[0].c_str(), sha.c_str());
            CK(sha == r[2]);
        }
        ++golden;
    }
    CK(golden >= 30);
    std::printf("chart_diagnose_check: %d fire, %d no-fire, %d MIDI golden rows\nchart_diagnose_check: OK\n", fires, cleans, golden);
    return 0;
}
