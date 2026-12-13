// Research bug audit RP-178 F6-01 / F6-02 (+F2-03): option tables of the midigenesis and midigenesis_ws command lines.
// cli.option_needs_value, cli.unknown_option, workspace.cli_option_needs_value and workspace.cli_option_unknown,
// converted to C++ by MG-969 (Round 7 HA; was cli_option_check.py). The programs are run as processes only.
// needs-value: a value option given without a value (at the end, or followed by another option) exits 2, names the
//   option ("--X needs a value") and writes nothing (no file named "true", no new workspace, no export).
// unknown: an unknown or misspelled option exits 2 with "unknown option --X", a "did you mean" hint for a near match,
//   and writes nothing; existing workspaces stay byte-identical (every file under WORK_DIR hashed with the test-only
//   sha256 of tests/harness before and after). Documented forms (`analyze --all FILE`, flags in any position) still
//   work. Every case of the old tables keeps its arguments, needle and hint; each carries its own assertion id.
// Prints "cli_option_check: OK" on success; exits 1 with "FAIL ..." lines otherwise.
// Usage: mg_core_tests cli_option_check legacy|ws needs-value|unknown EXE WORK_DIR
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/cli_option_check.assertion-map.md
#include "files.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::vector<std::string> g_failIds;
std::vector<std::string> g_failedCases;  // table case ids with at least one failed check (not printed)

struct CaseScope {
    explicit CaseScope(const char* id) : id_(id), start_(g_failIds.size()) {}
    ~CaseScope() {
        if (g_failIds.size() != start_) {
            g_failedCases.push_back(id_);
        }
    }
    CaseScope(const CaseScope&) = delete;
    CaseScope& operator=(const CaseScope&) = delete;

private:
    const char* id_;
    std::size_t start_;
};

void check(bool cond, const std::string& id, const std::string& what) {
    if (!cond) {
        g_failIds.push_back(id);
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);
    }
}

std::string text(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

// Python repr of a str (quote choice and escapes as Python prints them; UTF-8 kept).
std::string pyRepr(const std::string& s) {
    const bool dq = s.find('\'') != std::string::npos && s.find('"') == std::string::npos;
    const char q = dq ? '"' : '\'';
    std::string out(1, q);
    static const char* hex = "0123456789abcdef";
    for (const char ch : s) {
        const unsigned c = static_cast<unsigned char>(ch);
        if (ch == '\\' || ch == q) {
            out.push_back('\\');
            out.push_back(ch);
        } else if (ch == '\n') {
            out += "\\n";
        } else if (ch == '\r') {
            out += "\\r";
        } else if (ch == '\t') {
            out += "\\t";
        } else if (c < 0x20 || c == 0x7f) {
            out += "\\x";
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 0xF]);
        } else {
            out.push_back(ch);
        }
    }
    out.push_back(q);
    return out;
}

std::string head(const std::string& s, std::size_t n) { return s.substr(0, std::min(n, s.size())); }

struct Out {
    int code = -1;
    std::string out;
    std::string err;
};

Out run(const std::string& exe, const std::vector<std::string>& args, const fs::path& cwd) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = args;
    spec.workingDir = text(cwd);
    spec.timeoutSeconds = 300;
    const auto r = mgh::run(spec);
    return {r.exitCode, r.out, r.err};
}

// Every file under work with its hash (the write-nothing check).
std::map<std::string, std::string> tree(const fs::path& work) {
    std::map<std::string, std::string> out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(work, ec), end; !ec && it != end; it.increment(ec)) {
        if (it->is_regular_file(ec)) {
            std::string hash;
            try {
                hash = mgh::sha256File(it->path());
            } catch (const std::exception&) {
                hash = "(unreadable)";
            }
            out[text(it->path().lexically_relative(work).make_preferred())] = hash;
        }
    }
    return out;
}

std::string joined(const std::vector<std::string>& args) {
    std::string s;
    for (const auto& a : args) {
        s += (s.empty() ? "" : " ") + a;
    }
    return s;
}

void refused(const std::string& exe, const fs::path& work, const std::vector<std::string>& args,
             const std::string& needle, const std::string& hint, const char* caseId) {
    const CaseScope scope(caseId);
    const auto before = tree(work);
    const Out r = run(exe, args, work);
    const std::string t = joined(args);
    check(r.code == 2, "OPT-001",
          "'" + t + "' exits 2 (got " + std::to_string(r.code) + "; stdout " + pyRepr(head(r.out, 200)) + "; stderr " +
              pyRepr(head(r.err, 200)) + ")");
    const std::string said = r.err + r.out;  // with --json, midigenesis_ws puts the refusal in the JSON envelope
    check(said.find(needle) != std::string::npos, "OPT-002",
          "'" + t + "' names the option: " + pyRepr(needle) + " not in output " + pyRepr(head(said, 300)));
    if (!hint.empty()) {
        check(said.find("did you mean " + hint + "?") != std::string::npos, "OPT-003",
              "'" + t + "' suggests " + hint + ": output " + pyRepr(head(said, 300)));
    }
    const auto after = tree(work);
    std::set<std::pair<std::string, std::string>> changed;
    for (const auto& kv : before) {
        if (!after.count(kv.first) || after.at(kv.first) != kv.second) {
            changed.insert(kv);
        }
    }
    for (const auto& kv : after) {
        if (!before.count(kv.first) || before.at(kv.first) != kv.second) {
            changed.insert(kv);
        }
    }
    std::string shown = "[";
    int n = 0;
    for (const auto& [k, v] : changed) {
        if (n++ == 5) {
            break;
        }
        shown += (n > 1 ? ", (" : "(") + pyRepr(k) + ", " + pyRepr(v) + ")";
    }
    shown += "]";
    check(before == after, "OPT-004", "'" + t + "' wrote nothing (changed: " + shown + ")");
    std::error_code ec;
    check(!fs::exists(work / "true", ec), "OPT-005", "'" + t + "' left no file named 'true'");
}

std::string ok(const std::string& exe, const fs::path& work, const std::vector<std::string>& args,
               const std::string& what, const char* caseId) {
    const CaseScope scope(caseId);
    const Out r = run(exe, args, work);
    check(r.code == 0, "OPT-006",
          what + ": '" + joined(args) + "' exits 0 (got " + std::to_string(r.code) + "; stderr " +
              pyRepr(head(r.err, 300)) + ")");
    return r.out;
}

struct NeedsValue {
    std::vector<std::string> args;
    std::string option;
    const char* id;
};

struct Unknown {
    std::vector<std::string> args;
    std::string name;
    std::string hint;  // empty: no hint expected
    const char* id;
};

// --name=VALUE is refused with the name only: the value may be a key.
void secretStaysOut(const std::string& exe, const fs::path& work, const std::vector<std::string>& args, const char* id) {
    const CaseScope scope(id);
    const Out r = run(exe, args, work);
    const std::string said = r.out + r.err;
    const std::string option = args.back().substr(0, args.back().find('='));
    check(r.code == 2 && said.find(option) != std::string::npos, id, "refused, naming " + option + ": rc=" + std::to_string(r.code));
    check(said.find("sk-secret") == std::string::npos, id, "the value of " + option + " is not shown");
}

void legacy(const std::string& exe, const fs::path& work, const std::string& mode) {
    const std::string song = text(work / "song.mid");
    const std::string proj = text(work / "song.mgproj");
    const std::string x = text(work / "x.mid");
    ok(exe, work, {"generate", "--preset", "progressive_trance", "--seed", "3", "--out", song, "--project", proj},
       "fixture song", "OPT-LOK-0");
    if (mode == "needs-value") {
        const std::vector<NeedsValue> cases = {
            {{"generate", "--preset", "progressive_trance", "--out"}, "--out", "OPT-LNV-01"},
            {{"generate", "--out", x, "--title"}, "--title", "OPT-LNV-02"},
            {{"generate", "--title", "--out", x}, "--title", "OPT-LNV-03"},
            {{"generate", "--seed", "--out", x}, "--seed", "OPT-LNV-04"},
            {{"analyze", proj, "--weights"}, "--weights", "OPT-LNV-05"},
            {{"render", proj, "--out"}, "--out", "OPT-LNV-06"},
            {{"export", proj, "--dir", text(work / "b"), "--name"}, "--name", "OPT-LNV-07"},
            {{"export", proj, "--dir"}, "--dir", "OPT-LNV-08"},
            {{"av", proj, "--dir", text(work / "av"), "--fps"}, "--fps", "OPT-LNV-09"},
            {{"midi-export", proj, "--dir"}, "--dir", "OPT-LNV-10"},
            {{"batch", "cfg.json", "--dir"}, "--dir", "OPT-LNV-11"},
            {{"campaign", "--resume"}, "--resume", "OPT-LNV-12"},
            {{"campaign", "c.json", "--dir", text(work / "c"), "--max-jobs"}, "--max-jobs", "OPT-LNV-13"},
            {{"aliases", "--resolve"}, "--resolve", "OPT-LNV-14"},
            {{"strategies", "--search"}, "--search", "OPT-LNV-15"},
            {{"preview", "melody.motif_sequence", "--seed"}, "--seed", "OPT-LNV-16"},
            {{"pipeline", "p.json", "--project"}, "--project", "OPT-LNV-17"},
        };
        for (const auto& c : cases) {
            refused(exe, work, c.args, "option " + c.option + " needs a value", "", c.id);
        }
        return;
    }
    refused(exe, work, {"generate", "--preset", "progressive_trance", "--out", x, "--tempoo", "200"},
            "unknown option --tempoo for generate", "--tempo", "OPT-LUN-01");
    refused(exe, work, {"generate", "--preset", "progressive_trance", "--out", x, "--sed", "7"},
            "unknown option --sed", "--seed", "OPT-LUN-02");
    refused(exe, work, {"generate", "--preset", "progressive_trance", "--out", x, "--strict", "true"},
            "generate takes no file argument", "", "OPT-LUN-03");
    const std::vector<Unknown> cases = {
        {{"catalog", "--bogus"}, "--bogus", "", "OPT-LUN-04"},
        {{"presets", "--bogus"}, "--bogus", "", "OPT-LUN-05"},
        {{"validate", song, "--bogus"}, "--bogus", "", "OPT-LUN-06"},
        {{"analyze", proj, "--weight", "pop"}, "--weight", "--weights", "OPT-LUN-07"},
        {{"render", proj, "--outt", text(work / "r.wav")}, "--outt", "--out", "OPT-LUN-08"},
        {{"export", proj, "--dir", text(work / "b"), "--no-audo"}, "--no-audo", "--no-audio", "OPT-LUN-09"},
        {{"av", proj, "--dir", text(work / "av"), "--fsp", "30"}, "--fsp", "--fps", "OPT-LUN-10"},
        {{"midi-export", proj, "--dir", text(work / "m"), "--exclude-mute"}, "--exclude-mute", "--exclude-muted",
         "OPT-LUN-11"},
        {{"batch", "cfg.json", "--dir", text(work / "b"), "--bogus"}, "--bogus", "", "OPT-LUN-12"},
        {{"campaign", "c.json", "--dir", text(work / "c"), "--max-job", "2"}, "--max-job", "--max-jobs", "OPT-LUN-13"},
        {{"reproduce", "g.json", "--bogus"}, "--bogus", "", "OPT-LUN-14"},
        {{"aliases", "--reslove", "pop"}, "--reslove", "--resolve", "OPT-LUN-15"},
        {{"strategies", "--serch", "arp"}, "--serch", "--search", "OPT-LUN-16"},
        {{"preview", "melody.motif_sequence", "--bar", "4"}, "--bar", "--bars", "OPT-LUN-17"},
        {{"pipeline", "p.json", "--jsn"}, "--jsn", "--json", "OPT-LUN-18"},
    };
    for (const auto& c : cases) {
        refused(exe, work, c.args, "unknown option " + c.name, c.hint, c.id);
    }
    secretStaysOut(exe, work, {"generate", "--out", x, "--api-key=sk-secret"}, "OPT-LUN-19");
    secretStaysOut(exe, work, {"generate", "--out", x, "--seed=sk-secret"}, "OPT-LUN-20");
    secretStaysOut(exe, work, {"judge", "flip", "--token=sk-secret"}, "OPT-LUN-21");
    secretStaysOut(exe, work, {"mgl", "validate", "--token=sk-secret"}, "OPT-LUN-22");
    // Documented forms keep working: a flag before the file, and the same flag after it.
    ok(exe, work, {"analyze", "--all", proj}, "flag before the file", "OPT-LOK-1");
    ok(exe, work, {"analyze", proj, "--all"}, "flag after the file", "OPT-LOK-2");
    ok(exe, work, {"aliases", "--resolve", "calm ambient piece"}, "aliases --resolve", "OPT-LOK-3");
    ok(exe, work, {"strategies", "--include-disabled", "--search", "arp"}, "strategies flag and value", "OPT-LOK-4");
}

void ws(const std::string& exe, const fs::path& work, const std::string& mode) {
    const fs::path d = work / "w1";
    ok(exe, work, {"create", text(d), "--title", "Option table"}, "fixture workspace", "OPT-WOK-0");
    const std::string w = text(d);
    std::error_code ec;
    if (mode == "needs-value") {
        refused(exe, work, {"create", text(work / "w2"), "--title"}, "option --title needs a value", "", "OPT-WNV-01");
        check(!fs::exists(work / "w2", ec), "OPT-007", "create without a title value made no directory");
        refused(exe, work, {"create", text(work / "w3"), "--title", "--json"}, "option --title needs a value", "",
                "OPT-WNV-02");
        check(!fs::exists(work / "w3", ec), "OPT-008", "create --title --json made no directory");
        const std::vector<NeedsValue> cases = {
            {{"export", w, "--out"}, "--out", "OPT-WNV-03"},
            {{"export", w, "--out", text(work / "e.mid"), "--branch"}, "--branch", "OPT-WNV-04"},
            {{"history", w, "--limit"}, "--limit", "OPT-WNV-05"},
            {{"health", w, "--min-free-mb"}, "--min-free-mb", "OPT-WNV-06"},
            {{"import", "x.mid", "--into"}, "--into", "OPT-WNV-07"},
            {{"command", w, "--request"}, "--request", "OPT-WNV-08"},
            {{"compose", w, "--seed"}, "--seed", "OPT-WNV-09"},
            {{"merge", w, "--from", "a", "--into"}, "--into", "OPT-WNV-10"},
            {{"promote", w, "--candidate"}, "--candidate", "OPT-WNV-11"},
            {{"library", "list", "--index"}, "--index", "OPT-WNV-12"},
            {{"album", "set", w, "--file"}, "--file", "OPT-WNV-13"},
            {{"album", "export", w, "--out"}, "--out", "OPT-WNV-14"},
        };
        for (const auto& c : cases) {
            refused(exe, work, c.args, "option " + c.option + " needs a value", "", c.id);
        }
        return;
    }
    const std::vector<Unknown> cases = {
        {{"info", w, "--bogus"}, "--bogus", "", "OPT-WUN-01"},
        {{"info", w, "--json", "--bogus", "1"}, "--bogus", "", "OPT-WUN-02"},
        {{"export", w, "--out", text(work / "e.mid"), "--brach", "idea"}, "--brach", "--branch", "OPT-WUN-03"},
        {{"history", w, "--brach", "idea"}, "--brach", "--branch", "OPT-WUN-04"},
        {{"validate", w, "--bogus"}, "--bogus", "", "OPT-WUN-05"},
        {{"health", w, "--min-free", "99999999"}, "--min-free", "--min-free-mb", "OPT-WUN-06"},
        {{"create", text(work / "w4"), "--title", "T", "--bogus"}, "--bogus", "", "OPT-WUN-07"},
        {{"import", "x.mid", "--into", text(work / "w5"), "--titel", "T"}, "--titel", "--title", "OPT-WUN-08"},
        {{"command", w, "--request", "r.json", "--bogus"}, "--bogus", "", "OPT-WUN-09"},
        {{"compose", w, "--tempoo", "120"}, "--tempoo", "--tempo", "OPT-WUN-10"},
        {{"merge", w, "--from", "a", "--into", "b", "--bogus"}, "--bogus", "", "OPT-WUN-11"},
        {{"promote", w, "--candidate", "c", "--hash", "h", "--into", "b", "--aply"}, "--aply", "--apply",
         "OPT-WUN-12"},
        {{"library", "list", "--index", text(work / "lib.json"), "--recnt", "3"}, "--recnt", "--recent", "OPT-WUN-13"},
        {{"album", "show", w, "--colour"}, "--colour", "", "OPT-WUN-14"},
    };
    for (const auto& c : cases) {
        refused(exe, work, c.args, "unknown option " + c.name, c.hint, c.id);
    }
    secretStaysOut(exe, work, {"info", w, "--api-key=sk-secret"}, "OPT-WUN-15");
    secretStaysOut(exe, work, {"studio", "info", "--project", w, "--token=sk-secret"}, "OPT-WUN-16");
    check(!fs::exists(work / "w4", ec) && !fs::exists(work / "w5", ec), "OPT-009",
          "refused create/import made no workspace");
    ok(exe, work, {"info", "--json", w}, "flag before the directory", "OPT-WOK-1");
    ok(exe, work, {"history", w, "--branch", "main", "--limit", "5", "--json"}, "history with its options", "OPT-WOK-2");
}

}  // namespace

MG_TEST_MAIN_ARGS(cli_option_check, int argc, char** argv) {
    const std::vector<std::string> a(argv + 1, argv + argc);
    if (a.size() != 4 || (a[0] != "legacy" && a[0] != "ws") || (a[1] != "needs-value" && a[1] != "unknown")) {
        std::printf("Usage: mg_core_tests cli_option_check legacy|ws needs-value|unknown EXE WORK_DIR\n");
        return 2;
    }
    std::error_code ec;
    const std::string exe = text(fs::weakly_canonical(fs::absolute(u8path(a[2]), ec), ec).make_preferred());
    const fs::path work = fs::weakly_canonical(fs::absolute(u8path(a[3]), ec), ec).make_preferred();
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    if (a[0] == "legacy") {
        legacy(exe, work, a[1]);
    } else {
        ws(exe, work, a[1]);
    }
    if (!g_failIds.empty()) {
        std::printf("cli_option_check: %zu failure(s)\n", g_failIds.size());
        return 1;
    }
    std::printf("cli_option_check: OK\n");
    return 0;
}
