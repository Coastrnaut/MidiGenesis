// MG-1032 core.mg1032_registration (Qt-free, every preset): malformed registrations are refused before any work.
//   (a) the holdout hash record parser (corpus_holdout.cpp) on SYNTHETIC records written under a fresh temporary root
//       (never the repository's tests/fixtures/r6/holdout, never out/r6-holdout or its backup);
//   (b) the MCP project-summary URI and the review_candidate prompt arguments (resources.cpp).
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/resources.h"
#include "midigenesis/mcp/workspace.h"

namespace fs = std::filesystem;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s\n", what.c_str());
}

struct NoGit : mg::analysis::corpus::GitQuery {
    mg::Result<std::vector<std::string>> addedCommits(const std::string&) override { return std::vector<std::string>{}; }
    mg::Result<std::string> statusPorcelain(const std::string&) override { return std::string(); }
    mg::Result<bool> isAncestor(const std::string&, const std::string&) override { return false; }
};

void writeFile(const fs::path& p, const std::string& bytes) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << bytes;
}

const std::string kHex(64, 'a');
const std::string kHex2(64, 'b');

// A well-formed record over `lines` (entry lines without newline): entries, set line, final newline.
std::string record(const std::vector<std::string>& lines) {
    std::string body;
    for (std::size_t i = 0; i < lines.size(); ++i) body += (i ? "\n" : "") + lines[i];
    std::string text;
    for (const auto& l : lines) text += l + "\n";
    return text + "set " + mg::sha256Hex(body) + "\n";
}

void holdout(const fs::path& base) {
    NoGit git;
    int n = 0;
    auto verify = [&](const std::string& sealed) {
        const fs::path root = base / ("case" + std::to_string(++n));
        writeFile(root / "tests/fixtures/r6/holdout/sealed.sha256", sealed);
        writeFile(root / "tests/fixtures/r6/holdout/briefs/a.txt", "brief");
        writeFile(root / "tests/fixtures/r6/holdout/songs/b.mid", "song");
        return mg::analysis::corpus::holdoutVerify(root.string(), git);
    };
    const std::string a = kHex + "  briefs/a.txt", b = kHex2 + "  songs/b.mid";
    {
        const auto r = verify(record({a, b}));
        check(r.ok() && r.value()["outcome"].asString() == "sealed", "well-formed record keeps today's outcome");
    }
    struct Bad {
        const char* name;
        std::string text;
        std::string message;
    };
    const std::string lineMalformed = "line 1 malformed", general = "malformed: expected";
    std::string upper = kHex;
    upper[0] = 'A';
    const std::string goodSet = record({a, b}).substr(a.size() + b.size() + 2);
    const std::vector<Bad> bad = {
        {"upper-case hash", record({upper + "  briefs/a.txt", b}), lineMalformed},
        {"63-digit hash", record({kHex.substr(1) + "  briefs/a.txt", b}), lineMalformed},
        {"one space", record({kHex + " briefs/a.txt", b}), lineMalformed},
        {"folder other/", record({kHex + "  other/a.txt", b}), lineMalformed},
        {"name ..", record({kHex + "  songs/..", b}), lineMalformed},
        {"name .", record({kHex + "  songs/.", b}), lineMalformed},
        {"nested name", record({kHex + "  songs/a/b", b}), lineMalformed},
        {"duplicate path", record({a, kHex2 + "  briefs/a.txt"}), "paths not sorted or duplicated"},
        {"unsorted", record({b, a}), "paths not sorted or duplicated"},
        {"missing set line", a + "\n" + b + "\n", general},
        {"CR byte", a + "\r\n" + b + "\n" + goodSet, general},
        {"no final newline", record({a, b}).substr(0, record({a, b}).size() - 1), general},
        {"bad set hash", a + "\n" + b + "\nset " + kHex + "\n", "set hash does not recompute"},
        {"upper-case set hash", a + "\n" + b + "\nset " + upper + "\n", general},
    };
    for (const auto& c : bad) {
        const auto r = verify(c.text);
        check(!r.ok(), std::string("refused: ") + c.name);
        if (!r.ok()) {
            check(r.error().code == "corpus.holdout_record", std::string("code: ") + c.name + " " + r.error().code);
            check(r.error().message.find(c.message) != std::string::npos, std::string("message: ") + c.name + ": " + r.error().message);
        }
    }
}

void mcp(const fs::path& base) {
    fs::create_directories(base / "root");
    mg::mcp::WorkspaceConfig config;
    config.roots = {fs::absolute(base / "root")};
    auto ws = mg::mcp::WorkspaceSessions::create(config);
    check(ws.ok(), "workspace");
    if (!ws.ok()) return;
    auto& w = *ws.value();
    const auto sid = w.openSession();
    check(sid.ok(), "session");
    const auto project = w.createSessionProject(sid.value(), "t");
    check(project.ok(), "session project");
    if (!sid.ok() || !project.ok()) return;
    const std::string s = sid.value(), p = project.value()->id;
    mg::mcp::PermissionPolicy permissions;
    check(permissions.grant("score.read").ok(), "grant score.read");
    auto read = [&](const std::string& uri, mg::mcp::ResourceError* errOut = nullptr) {
        mg::mcp::ResourceError e;
        auto r = mg::mcp::readResource(mg::Json(uri), &w, permissions, e);
        if (errOut) *errOut = e;
        return r.has_value();
    };
    const std::string good = "midigenesis://session/" + s + "/project/" + p + "/summary";
    check(read(good), "well-formed summary URI reaches the session lookup");
    std::string upperS = s;
    upperS[2] = upperS[2] >= 'a' ? static_cast<char>(upperS[2] - 32) : 'A';
    const std::vector<std::string> badUris = {
        "midigenesis://session/" + upperS + "/project/" + p + "/summary",
        "midigenesis://session/" + s.substr(0, 33) + "/project/" + p + "/summary",
        "midigenesis://session/" + s + "/project/" + p + "/summary/extra",
        "midigenesis://session/" + s + "/project/" + p + "/summary?x=1",
        good + "/",
        "midigenesis://session/" + s + "/project/" + p + "/x/summary",
        "midigenesis://session/" + s + "/project/" + s + "/summary",
        "MIDIGENESIS://session/" + s + "/project/" + p + "/summary",
        "midigenesis://session/s_" + std::string(32, '0') + "/project/" + p + "/summary",  // well formed, unknown
    };
    for (const auto& u : badUris) {
        mg::mcp::ResourceError e;
        check(!read(u, &e) && e.message == "Resource not found", "summary URI refused: " + u);
    }
    const std::string hex32(32, 'a');
    auto prompt = [&](const std::string& sidV, const std::string& pidV, const std::string& cidV, std::string* argument) {
        mg::Json args = mg::Json::object();
        args["session_id"] = mg::Json(sidV);
        args["project_id"] = mg::Json(pidV);
        args["candidate_id"] = mg::Json(cidV);
        mg::mcp::ResourceError e;
        const auto r = mg::mcp::getPrompt(mg::Json("review_candidate"), args, e);
        if (!r && argument) *argument = e.data["argument"].isString() ? e.data["argument"].asString() : "";
        return r.has_value();
    };
    check(prompt("s_" + hex32, "p_" + hex32, "c_" + hex32, nullptr), "well-formed prompt ids accepted");
    struct BadArg {
        std::string sidV, pidV, cidV, argument;
    };
    const std::vector<BadArg> badArgs = {
        {"S_" + hex32, "p_" + hex32, "c_" + hex32, "session_id"},
        {"s_" + hex32.substr(1), "p_" + hex32, "c_" + hex32, "session_id"},
        {"s_" + hex32, "p_" + hex32 + "\n", "c_" + hex32, "project_id"},
        {"s_" + hex32, "c_" + hex32, "c_" + hex32, "project_id"},
        {"s_" + hex32, "p_" + hex32, "c_" + std::string(32, 'G'), "candidate_id"},
        {"s_" + hex32, "p_" + hex32, "", "candidate_id"},
    };
    for (const auto& b : badArgs) {
        std::string argument;
        check(!prompt(b.sidV, b.pidV, b.cidV, &argument) && argument == b.argument, "prompt argument refused: " + b.argument);
    }
}

}  // namespace

MG_TEST_MAIN(mg1032_registration_check) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path base = fs::temp_directory_path() / ("mg1032_registration_" + std::to_string(stamp));
    holdout(base / "holdout");
    mcp(base / "mcp");
    std::error_code ec;
    fs::remove_all(base, ec);
    if (failures) {
        std::fprintf(stderr, "mg1032_registration_check: %d failures\n", failures);
        return 1;
    }
    std::puts("mg1032_registration_check: OK");
    return 0;
}
