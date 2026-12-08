// Process test of `midigenesis_ws compose` (research mismatch item 12: the full-song revision loop as a product verb)
// workspace.ws_compose_cli, converted to C++ by MG-969 (Round 7 HA; was compose_cli_check.py). The real
// midigenesis_ws is driven as a process only; JSON is read with the test-only reader of tests/harness.
// Checks: create a workspace; refusals with nothing written (unknown option, --rounds outside 0..3, unknown preset, a
// missing workspace); compose a short song offline (--form A:8,B:8) with one critique round: JSON report with stages,
// review stop, zero provider calls, a proposal on a draft branch and main unchanged; the proposal exports as MIDI with
// `export --branch`; main's history is unchanged; the text form names the branch and says main is unchanged. A report
// missing a field the old check indexed ends the run with a FAIL line (the old check raised). Prints
// "compose_cli_check: OK" on success; exits 1 with "FAIL ..." lines otherwise.
// Usage: mg_core_tests compose_cli_check WS_EXE WORK_DIR
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/compose_cli_check.assertion-map.md
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <cstdio>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

using mgh::JsonValue;

int g_fails = 0;

void check(bool cond, const std::string& id, const std::string& what) {
    if (!cond) {
        ++g_fails;
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);
        (void)id;
    }
}

struct Missing {
    std::string id;
    std::string field;
};

std::string text(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

struct Out {
    int code = -1;
    std::string out;
    std::string err;
};

Out run(const std::string& exe, std::vector<std::string> args) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = std::move(args);
    spec.timeoutSeconds = 300;
    const auto r = mgh::run(spec);
    return {r.exitCode, r.out, r.err};
}

struct JsonOut {
    int code = -1;
    std::optional<JsonValue> doc;  // nullopt: not JSON (err then holds stdout + stderr)
    std::string err;
};

JsonOut runJson(const std::string& exe, std::vector<std::string> args) {
    args.push_back("--json");
    const Out r = run(exe, std::move(args));
    try {
        return {r.code, mgh::parseJson(r.out), r.err};
    } catch (const mgh::JsonError&) {
        return {r.code, std::nullopt, r.out + r.err};
    }
}

bool truthy(const std::optional<JsonValue>& v) {
    if (!v) {
        return false;
    }
    switch (v->kind) {
        case JsonValue::Kind::Null:
            return false;
        case JsonValue::Kind::Bool:
            return v->boolean;
        case JsonValue::Kind::Number:
            try {
                return std::stod(v->text) != 0.0;
            } catch (...) {
                return true;
            }
        case JsonValue::Kind::String:
            return !v->text.empty();
        case JsonValue::Kind::Array:
            return !v->items.empty();
        case JsonValue::Kind::Object:
            return !v->members.empty();
    }
    return false;
}

// j[key] of the old check: a missing member ends the run.
const JsonValue& need(const JsonValue& v, const std::string& key, const std::string& id) {
    const JsonValue* m = v.find(key);
    if (!m) {
        throw Missing{id, key};
    }
    return *m;
}

bool numberIs(const JsonValue& v, double want) {
    if (v.kind != JsonValue::Kind::Number) {
        return false;
    }
    try {
        return std::stod(v.text) == want;
    } catch (...) {
        return false;
    }
}

std::string shown(const JsonValue& v) { return v.kind == JsonValue::Kind::String ? v.text : mgh::canonical(v); }

std::vector<std::string> branches(const std::string& exe, const std::string& ws) {
    constexpr const char* kBranchesId = "CMP-017";  // info without a branches list (raised in the old check)
    const JsonOut j = runJson(exe, {"info", ws});
    std::vector<std::string> names;
    if (!truthy(j.doc)) {
        return names;
    }
    for (const auto& b : need(*j.doc, "branches", kBranchesId).items) {
        names.push_back(need(b, "name", kBranchesId).text);
    }
    return names;
}

std::string pyStrList(const std::vector<std::string>& v) {
    std::string s = "[";
    for (std::size_t k = 0; k < v.size(); ++k) {
        s += (k ? ", '" : "'") + v[k] + "'";
    }
    return s + "]";
}

bool contains(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& x : v) {
        if (x == s) {
            return true;
        }
    }
    return false;
}

int body(const std::string& exe, const fs::path& work) {
    constexpr const char* kReportId = "CMP-018";  // a compose report missing a field the old check indexed
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const std::string ws = text((work / "song").make_preferred());
    JsonOut j = runJson(exe, {"create", ws, "--title", "Compose route"});
    check(j.code == 0, "CMP-001", "create: rc=" + std::to_string(j.code) + " " + j.err);
    const JsonOut histBefore = runJson(exe, {"history", ws});
    const std::vector<std::string> before = branches(exe, ws);

    Out r = run(exe, {"compose", ws, "--provider", "claude"});
    check(r.code == 2, "CMP-002", "unknown option refused with exit 2: rc=" + std::to_string(r.code));
    r = run(exe, {"compose", ws, "--rounds", "9"});
    check(r.code == 2, "CMP-003", "--rounds 9 refused with exit 2: rc=" + std::to_string(r.code));
    r = run(exe, {"compose", ws, "--preset", "no_such_preset"});
    check(r.code == 2 && r.err.find("unknown preset") != std::string::npos, "CMP-004",
          "unknown preset refused: rc=" + std::to_string(r.code) + " " + r.err);
    r = run(exe, {"compose", text((work / "missing").make_preferred())});
    check(r.code != 0, "CMP-005", "missing workspace refused: rc=" + std::to_string(r.code));
    check(branches(exe, ws) == before, "CMP-006", "refusals wrote nothing");

    j = runJson(exe, {"compose", ws, "--preset", "progressive_trance", "--form", "A:8,B:8", "--seed", "11", "--title",
                      "Short study", "--rounds", "1"});
    const JsonValue* okV = j.doc ? j.doc->find("ok") : nullptr;
    check(j.code == 0 && truthy(j.doc) && okV && truthy(std::optional<JsonValue>(*okV)), "CMP-007",
          "compose: rc=" + std::to_string(j.code) + " " + (truthy(j.doc) ? mgh::canonical(*j.doc) : j.err));
    if (truthy(j.doc)) {
        const JsonValue& doc = *j.doc;
        const JsonValue& rep = need(doc, "report", kReportId);
        const JsonValue& title = need(doc, "title", kReportId);
        const JsonValue& bars = need(rep, "bars", kReportId);
        check(title.kind == JsonValue::Kind::String && title.text == "Short study" && numberIs(bars, 16), "CMP-008",
              "title and bars: " + shown(title) + " " + shown(bars));
        std::vector<std::string> stages;
        for (const auto& s : need(rep, "stages", kReportId).items) {
            stages.push_back(need(s, "name", kReportId).text);
        }
        check(stages == std::vector<std::string>{"plan", "foundation", "rhythm", "orchestration", "review"}, "CMP-009",
              "stages: " + pyStrList(stages));
        const JsonValue& stop = need(rep, "critique_stop", kReportId);
        const bool stopSet = !(stop.kind == JsonValue::Kind::String && stop.text.empty());
        const bool offline = stopSet && numberIs(need(rep, "calls", kReportId), 0) &&
                             numberIs(need(doc, "provider_calls", kReportId), 0) &&
                             need(rep, "variant", kReportId).kind == JsonValue::Kind::String &&
                             need(rep, "variant", kReportId).text == "offline";
        check(offline, "CMP-010", "offline review: " + shown(stop));
        const JsonValue& mu = need(doc, "main_unchanged", kReportId);
        check(mu.kind == JsonValue::Kind::Bool && mu.boolean, "CMP-011", "main unchanged");
        const JsonValue& branchV = need(need(doc, "proposal", kReportId), "branch", kReportId);
        const std::string branch = branchV.kind == JsonValue::Kind::String ? branchV.text : std::string();
        check(!branch.empty() && branch != "main" && contains(branches(exe, ws), branch), "CMP-012",
              "proposal branch " + shown(branchV) + " listed");
        const fs::path mid = (work / "proposal.mid").make_preferred();
        const JsonOut ej = runJson(exe, {"export", ws, "--branch", branch, "--out", text(mid)});
        const bool exported = ej.code == 0 && fs::exists(mid, ec) && fs::file_size(mid, ec) > 100;
        check(exported, "CMP-013",
              "export of the proposal: rc=" + std::to_string(ej.code) + " " +
                  (truthy(ej.doc) ? mgh::canonical(*ej.doc) : ej.err));
    }
    const JsonOut histAfter = runJson(exe, {"history", ws});
    const bool sameHistory = (!histBefore.doc && !histAfter.doc) ||
                             (histBefore.doc && histAfter.doc &&
                              !mgh::firstDifference(*histBefore.doc, *histAfter.doc).has_value());
    check(sameHistory, "CMP-014", "main's history unchanged");

    r = run(exe, {"compose", ws, "--form", "A:8", "--rounds", "0"});
    check(r.code == 0 && r.out.find("main unchanged") != std::string::npos &&
              r.out.find("no provider was contacted") != std::string::npos &&
              r.out.find("draft branch") != std::string::npos,
          "CMP-015", "text form: rc=" + std::to_string(r.code) + " " + r.out + " " + r.err);
    r = run(exe, {"--help"});
    check(r.out.find("midigenesis_ws compose DIR") != std::string::npos, "CMP-016", "usage lists compose");

    if (g_fails != 0) {
        return 1;
    }
    std::printf("compose_cli_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(compose_cli_check, int argc, char** argv) {
    if (argc != 3) {
        std::printf("Usage: mg_core_tests compose_cli_check WS_EXE WORK_DIR\n");
        return 2;
    }
    try {
        return body(argv[1], u8path(argv[2]));
    } catch (const Missing& m) {
        std::printf("FAIL %s: missing field %s\n", m.id.c_str(), m.field.c_str());
        std::fflush(stdout);
        return 1;
    }
}
