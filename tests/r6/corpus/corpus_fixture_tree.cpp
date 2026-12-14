// MG-974 (the platform plan HC): test-only port of make_tree() and the planted variants; see corpus_fixture_tree.h.
#include "corpus_fixture_tree.h"

#include "files.h"
#include "r6_test_util.h"

#include <string>
#include <vector>

namespace ctree {

namespace fs = std::filesystem;
using mgh::JsonValue;

const char* const kRun = "ev/MG-286/real-claude-20261201T2103Z";

namespace {

const char* const kPlanA = "MGL 1\nCOMPOSITION \"A\"\nKEY D_MINOR\nTEMPO 66\n";
const char* const kPlanB = "MGL 1\nCOMPOSITION \"B\"\nKEY G_MAJOR\nTEMPO 112\n";

JsonValue with(JsonValue base, const std::vector<std::pair<std::string, JsonValue>>& over) {
    for (const auto& [k, v] : over) {
        base.members[k] = v;
    }
    return base;
}

std::string jl(const std::vector<JsonValue>& rows) {
    std::string out;
    for (const auto& r : rows) {
        out += r6t::pyDumps(r) + "\n";
    }
    return out;
}

JsonValue r1() {
    return r6t::J(R"({"event": "result", "id": "T/claude#1@2026-12-01T21:00:00.000Z", "input_tokens": 10,
        "output_tokens": 9000, "ok": true, "reasoning_tokens": 0, "request_id": "req_x", "response_model": "claude-opus-5-5",
        "stop_reason": "max_tokens", "utc": "2026-12-01T21:00:09.000Z", "wall_ms": 9000, "charged_usd": 0.1})");
}

JsonValue sources() {
    return r6t::J(R"({"schema": "midigenesis.r6.corpus_sources.v1",
        "sources": [{"id": "fx-claude", "kind": "mg286_run", "path": "ev/MG-286/real-claude-20261201T2103Z",
                     "provider": "claude", "date": "2026-12-01"}],
        "scan_roots": ["ev/MG-286"],
        "default_output_caps": {"claude": {"tokens": 8192, "source": "fixture"}, "local": {"tokens": 16384, "source": "fixture"}}})");
}

}  // namespace

void makeTree(const fs::path& root) {
    const fs::path run = root / r6t::u8path(kRun);
    r6t::writeFile(run / "mgl" / "claude-direct-mgl_P001_2026.mgl", kPlanA);
    r6t::writeFile(run / "mgl" / "claude-tools_P001_2026.mgl", kPlanB);
    JsonValue base = r6t::J(R"({"model": "claude-opus-5-5", "real": true, "mock": false, "requests": 2, "repairs": 1,
        "input_tokens": 100, "output_tokens": 50, "reasoning_tokens": 0, "millis": 1000.0,
        "stop_reasons": ["end_turn", "end_turn"], "usd": 0.01})");
    std::string ab;
    for (int i = 0; i < 32; ++i) {
        ab += "ab";
    }
    base.members["midi_sha256"] = r6t::str(ab);
    const JsonValue shaA = r6t::str(mgh::sha256Hex(kPlanA));
    const JsonValue shaB = r6t::str(mgh::sha256Hex(kPlanB));
    const auto cell = [&](const char* arm, const char* prompt, const char* status, const JsonValue& sha) {
        return with(base, {{"arm", r6t::str(arm)}, {"prompt", r6t::str(prompt)}, {"seed", r6t::num(2026)},
                           {"status", r6t::str(status)}, {"mgl_sha256", sha}});
    };
    std::vector<JsonValue> cells = {cell("claude-direct-mgl", "P001", "ok", shaA), cell("A4", "P001", "ok", shaA),
                                    cell("claude-tools", "P001", "ok", shaB), cell("claude-tools", "P002", "failed", r6t::null())};
    cells[1].members["requests"] = r6t::num(0);
    r6t::writeFile(run / "cells.jsonl", jl(cells));
    const JsonValue d1 = r6t::J(R"({"event": "dispatch", "id": "T/claude#1@2026-12-01T21:00:00.000Z", "max_tokens": 8192,
        "model": "claude-opus-5-5", "provider": "claude", "target": "T/claude", "utc": "2026-12-01T21:00:00.000Z"})");
    const JsonValue d2 = with(d1, {{"id", r6t::str("T/claude#2@2026-12-01T21:01:00.000Z")},
                                   {"utc", r6t::str("2026-12-01T21:01:00.000Z")}, {"max_tokens", r6t::num(4096)}});
    const JsonValue res2 = with(r1(), {{"id", r6t::str("T/claude#2@2026-12-01T21:01:00.000Z")}, {"output_tokens", r6t::num(4096)},
                                       {"request_id", r6t::str("req_y")}});
    const JsonValue d3 = with(d1, {{"id", r6t::str("T/claude#3@2026-12-01T21:02:00.000Z")}, {"utc", r6t::str("2026-12-01T21:02:00.000Z")}});
    r6t::writeFile(run / "wire.jsonl", jl({d1, r1(), d2, res2, d3}));
    JsonValue results = r6t::J(R"({"wire": {"results": []}})");
    results.members["wire"].members["results"].items.push_back(r1());
    r6t::writeFile(run / "result.json", r6t::pyDumps(results));
    r6t::writeFile(root / "sources.json", r6t::pyDumps(sources(), 1));
}

void plantIdenticalDuplicate(const fs::path& root) {
    const fs::path p = root / r6t::u8path(kRun) / "cells.jsonl";
    const std::string rows = r6t::readFile(p);
    r6t::writeFile(p, rows + rows.substr(0, rows.find('\n')) + "\n");
}

void plantConflictingDuplicate(const fs::path& root) {
    JsonValue results = r6t::J(R"({"wire": {"results": []}})");
    results.members["wire"].members["results"].items.push_back(with(r1(), {{"output_tokens", r6t::num(1)}}));
    r6t::writeFile(root / r6t::u8path(kRun) / "result.json", r6t::pyDumps(results));
}

void plantHashMismatch(const fs::path& root) {
    const fs::path p = root / r6t::u8path(kRun) / "mgl" / "claude-direct-mgl_P001_2026.mgl";
    r6t::writeFile(p, r6t::readFile(p) + "SECTION X 4 BARS\n");
}

void plantUnknownSource(const fs::path& root) {
    JsonValue s = r6t::J(r6t::readFile(root / "sources.json"));
    s.members["sources"].items.push_back(
        r6t::J(R"({"id": "mystery", "kind": "chat_export", "path": "ev/MG-286/real-claude-20261201T2103Z", "date": "2026-12-01"})"));
    r6t::writeFile(root / "sources.json", r6t::pyDumps(s));
}

void plantMissingSourcePath(const fs::path& root) {
    JsonValue s = r6t::J(r6t::readFile(root / "sources.json"));
    s.members["sources"].items[0].members["path"] = r6t::str("ev/MG-286/real-gone");
    r6t::writeFile(root / "sources.json", r6t::pyDumps(s));
}

void plantUnlistedDir(const fs::path& root) {
    std::error_code ec;
    fs::create_directories(root / "ev" / "MG-286" / "real-other", ec);
}

}  // namespace ctree
