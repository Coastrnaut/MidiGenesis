#pragma once
// MG-3592 T003: the captured proof D cases, shared by the Qt-free half (core.proof_d_cases) and the GUI half
// (test_proof_d_cases). One folder per case under tests/fixtures/proof_d/cases/<case-id>/:
//   case.json             id, verb (create|ask|section_edit|global_change), kind (success|refusal|ambiguity|cancel|stale|
//                         other), fixture, selection, sentence, steps, expected_outcome, expected_delta
//                         (versions_added, score_hash_before, score_hash_after, candidates_added)
//   reply.txt             the stored reply the fake claude returns (case mode, MG_FAKE_CLAUDE_CASE)
//   expected_request.txt  the exact transmitted text: system prompt, a blank line, the user turn (LF; compared byte for
//                         byte; the first differing line is printed)
// Test-only; reads files under the fixture folder only.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::test::proofd {

struct ExpectedDelta {
    std::int64_t versionsAdded = 0;
    std::string scoreHashBefore, scoreHashAfter;  // "" = not checked (create: no base)
    std::int64_t candidatesAdded = 0;
};

struct CapturedCase {
    std::string id, verb, kind, fixture, sentence;
    mg::Json selection;  // {tracks, begin, end} or null
    mg::Json steps;      // optional GUI steps {cancel_at, edit_before_apply, answer_question}
    std::string expectedOutcome;
    ExpectedDelta delta;
    std::string reply;            // reply.txt
    std::string expectedRequest;  // expected_request.txt ("" when missing)
    bool hasExpectedRequest = false;
    std::filesystem::path dir;
};

inline std::optional<std::string> readText(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// Reads one case folder; an error text when a required file or field is missing.
inline std::optional<CapturedCase> loadCase(const std::filesystem::path& dir, std::string& error) {
    CapturedCase c;
    c.dir = dir;
    const auto cj = readText(dir / "case.json");
    if (!cj) {
        error = "case.json missing in " + dir.string();
        return std::nullopt;
    }
    auto j = mg::Json::parse(*cj);
    if (!j || !j.value().isObject()) {
        error = "case.json does not read in " + dir.string();
        return std::nullopt;
    }
    const mg::Json& o = j.value();
    c.id = o["id"].asString();
    c.verb = o["verb"].asString();
    c.kind = o["kind"].asString();
    c.fixture = o["fixture"].asString();
    c.sentence = o["sentence"].asString();
    c.selection = o["selection"];
    c.steps = o["steps"];
    c.expectedOutcome = o["expected_outcome"].asString();
    const mg::Json& d = o["expected_delta"];
    c.delta = ExpectedDelta{d["versions_added"].asInt(), d["score_hash_before"].asString(), d["score_hash_after"].asString(),
                            d["candidates_added"].asInt()};
    if (c.id.empty() || c.id != dir.filename().string()) {
        error = "case id '" + c.id + "' differs from its folder " + dir.filename().string();
        return std::nullopt;
    }
    if (c.verb != "create" && c.verb != "ask" && c.verb != "section_edit" && c.verb != "global_change") {
        error = c.id + ": unknown verb " + c.verb;
        return std::nullopt;
    }
    // reply.txt: absent only for a case that never sends (a question is asked first).
    if (const auto reply = readText(dir / "reply.txt")) c.reply = *reply;
    if (auto e = readText(dir / "expected_request.txt")) {
        c.expectedRequest = *e;
        c.hasExpectedRequest = true;
    }
    return c;
}

// Every case folder, sorted by id (the 24 first in c, a, s, g order, then the round-trip cases ra-*).
inline std::vector<std::filesystem::path> caseFolders(const std::filesystem::path& root) {
    std::vector<std::filesystem::path> out;
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(root, ec))
        if (e.is_directory()) out.push_back(e.path());
    auto rank = [](const std::string& id) {
        const std::string order = "casgr";
        const auto p = order.find(id.empty() ? 'z' : id[0]);
        return p == std::string::npos ? 9 : static_cast<int>(p);
    };
    std::sort(out.begin(), out.end(), [&](const auto& a, const auto& b) {
        const std::string x = a.filename().string(), y = b.filename().string();
        return rank(x) != rank(y) ? rank(x) < rank(y) : x < y;
    });
    return out;
}

// "" when equal; otherwise the first differing line (1-based) with both texts of that line.
inline std::string firstDifference(const std::string& expected, const std::string& actual) {
    if (expected == actual) return {};
    std::size_t line = 1, start = 0, i = 0;
    for (; i < std::min(expected.size(), actual.size()) && expected[i] == actual[i]; ++i)
        if (expected[i] == '\n') {
            ++line;
            start = i + 1;
        }
    auto lineOf = [&](const std::string& s) {
        const auto end = s.find('\n', start);
        return start <= s.size() ? s.substr(start, end == std::string::npos ? std::string::npos : end - start) : std::string{};
    };
    return "line " + std::to_string(line) + ": expected '" + lineOf(expected) + "', got '" + lineOf(actual) + "'";
}

// The result line of one case (contracts/proof-d.md).
inline std::string resultLine(const CapturedCase& c, const std::string& actual, bool textOk, bool deltaOk) {
    const bool pass = actual == c.expectedOutcome && textOk && deltaOk;
    return c.id + " " + c.verb + " " + c.kind + " expected=" + c.expectedOutcome + " actual=" + actual + " text=" +
           (textOk ? "yes" : "no") + " delta=" + (deltaOk ? "yes" : "no") + " " + (pass ? "PASS" : "FAIL");
}

// A repeatable identifier stream (fixed clock, counting bytes), so both halves mint the same revision ids and the
// request's BASE line is the same bytes in core.proof_d_cases and test_proof_d_cases.
inline std::unique_ptr<mg::ws::IdGenerator> repeatableIds() {
    auto n = std::make_shared<std::uint8_t>(std::uint8_t{0});
    return std::make_unique<mg::ws::IdGenerator>([] { return std::int64_t{1765670400000}; },
                                                 [n](std::uint8_t* out, std::size_t k) {
                                                     for (std::size_t i = 0; i < k; ++i) out[i] = static_cast<std::uint8_t>((*n)++);
                                                     return true;
                                                 });
}

// The case's manual note edit: the first note of the "02 Snare" lane changes velocity (not through the chart).
inline mg::Composition manualEdit(mg::Composition c) {
    for (auto& t : c.tracks)
        if (t.name == "02 Snare" && !t.notes.empty()) t.notes.front().velocity = t.notes.front().velocity > 64 ? 30 : 120;
    return c;
}

inline bool commitScore(mg::ws::WorkspaceService& svc, const mg::Composition& score, const std::string& reason,
                        mg::ws::ChangeKind kind = mg::ws::ChangeKind::ManualEdit) {
    auto h = svc.snapshot("main");
    if (!h.ok()) return false;
    auto env = mg::ws::envelopeFromScore(score);
    if (!env.ok()) return false;
    mg::ws::ChangeRequest change{"main", h.value().token.str(), env.value(), kind, reason, "song", {}};
    return svc.commit(change, mg::ws::Actor::user()).ok();
}

// The song a case starts from, the same in both halves: the fixture chart imported, then the case's locks and a manual
// edit made before the request ("" = ready; otherwise what failed).
inline std::string setupSong(mg::ws::WorkspaceService& svc, const CapturedCase& c, const std::filesystem::path& repoRoot) {
    if (c.fixture.empty()) return {};
    auto text = readText(repoRoot / c.fixture);
    if (!text) return "fixture missing: " + c.fixture;
    // LF only, whatever the checkout did to the fixture's line ends, so the request bytes are the same everywhere.
    text->erase(std::remove(text->begin(), text->end(), '\r'), text->end());
    mg::ws::Actor person = mg::ws::Actor::user();
    person.fileImport = true;
    const auto d = c.fixture.find("funk") != std::string::npos ? mg::chart::Dialect::Funk : mg::chart::Dialect::Industrial;
    if (auto r = mg::ws::chartproj::importChart(svc, "main", *text, d, "claude-test", person); !r.ok()) return "fixture: " + r.error().code;
    if (!c.steps["locks"].asArray().empty()) {
        mg::Composition s = svc.snapshot("main").value().envelope.score;
        for (const auto& lane : c.steps["locks"].asArray())
            for (auto& t : s.tracks)
                if (t.name == lane.asString()) t.locked = true;
        if (!commitScore(svc, s, "lock", mg::ws::ChangeKind::LockChange)) return "lock commit refused";
    }
    if (c.steps["manual_edit"].asString() == "before_request" &&
        !commitScore(svc, manualEdit(svc.snapshot("main").value().envelope.score), "manual edit"))
        return "manual edit refused";
    return {};
}

// T004 zero-call guard: the PATH with every folder that holds a `claude` program removed, so nothing in the run can
// find the real CLI; the fake is always passed by absolute path. Entries are split on ';' (Windows) or ':' (elsewhere).
inline std::string pathWithoutClaude(const std::string& path) {
#ifdef _WIN32
    const char sep = ';';
    const char* names[] = {"claude.exe", "claude.cmd", "claude.bat", "claude.ps1", "claude"};
#else
    const char sep = ':';
    const char* names[] = {"claude"};
#endif
    std::string out;
    std::size_t at = 0;
    while (at <= path.size()) {
        const auto end = std::min(path.find(sep, at), path.size());
        const std::string dir = path.substr(at, end - at);
        bool holds = false;
        std::error_code ec;
        for (const char* n : names) holds = holds || (!dir.empty() && std::filesystem::exists(std::filesystem::path(dir) / n, ec));
        if (!dir.empty() && !holds) out += (out.empty() ? "" : std::string(1, sep)) + dir;
        at = end + 1;
    }
    return out;
}

}  // namespace mg::test::proofd
