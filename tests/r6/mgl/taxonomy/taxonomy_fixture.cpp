// MG-974 (the platform plan HC): test-only port of fixture.py; see taxonomy_fixture.h.
#include "taxonomy_fixture.h"

#include "r6_test_util.h"

#include <utility>

namespace tax {

const char* const kCanary = "MG739-CANARY-UNREDACTED";
const char* const kFreeText = "track 'ARP' REGISTER D6..D8 leaves the range";

namespace {

// fixture.py make_root(root) without a canary, file by file.
const std::vector<std::pair<std::string, std::string>> kFiles = {
    {"ev/MG-201/session.json", R"J({"recorded": "2026-11-30", "session": {"session_id": "fixture-session", "subtype": "success", "num_turns": 3, "usage": {"input_tokens": 1}, "modelUsage": {"claude-opus-5-5": {}}}})J"},
    {"ev/MG-286/real-qwen/cells.jsonl", R"J({"arm": "local-llm", "error": "bench.real.invalid_plan: 21:79: error mgl.parse.unexpected_token: unexpected Identifier 'RISE' in block [gen.bad_range] (hint: track items)", "mgl_sha256": null, "model": "qwen/qwen3.8-27b", "prompt": "P001", "repairs": 1, "requests": 2, "seed": 1, "status": "failed", "stop_reasons": ["end_turn"]}
{"arm": "local-llm", "mgl_sha256": "b54302deed07bd68b294715f5e0d0f039436cb1882a1954f971819cc3f4f858b", "model": "qwen/qwen3.8-27b", "prompt": "P002", "repairs": 0, "requests": 2, "seed": 1, "status": "ok", "stop_reasons": ["end_turn"]}
{"arm": "local-llm", "error": "provider timeout after 600 s", "mgl_sha256": null, "model": "qwen/qwen3.8-27b", "prompt": "P003", "repairs": 0, "requests": 2, "seed": 1, "status": "failed", "stop_reasons": ["end_turn"]}
)J"},
    {"ev/MG-286/real-qwen/mgl/local-llm_P002_1.mgl", R"J(MGL 1
COMPOSITION "Fixture"
KEY C_MAJOR
TEMPO 100
)J"},
    {"ev/MG-286/real-qwen/wire.jsonl", R"J({"event": "dispatch", "id": "MG-286/local#1@2026-12-02T01:00:00.000Z", "max_tokens": 8192, "model": "qwen/qwen3.8-27b", "provider": "local", "utc": "2026-12-02T01:00:00.000Z"}
{"event": "result", "id": "MG-286/local#1@2026-12-02T01:00:00.000Z", "input_tokens": 10, "ok": true, "output_tokens": 5, "response_model": "qwen/qwen3.8-27b", "stop_reason": "end_turn", "utc": "2026-12-02T01:00:01.000Z", "wall_ms": 1000}
)J"},
    {"ev/MG-642/real-song/preflight.json", R"J({"claude_model": "claude-opus-5-5", "qwen_model": "qwen/qwen3.8-27b", "stages": [{"key": "S1", "lane": "claude"}, {"key": "S2", "lane": "claude"}, {"key": "S6", "lane": "qwen"}]})J"},
    {"ev/MG-642/real-song/stages/S1.json", R"J({"ok": true, "rulesRun": ["lint.range.role_gate", "lint.names.duplicate"]})J"},
    {"ev/MG-642/real-song/stages/S1.turn1.refused.json", R"J({"reasons": ["lint.range.role_gate | 33:1 | track 'ARP' REGISTER D6..D8 leaves the range", "lint.zz.not_registered | 2:1 | an unregistered planted code"], "refused": true, "stage": "S1", "turn": 1})J"},
    {"ev/MG-642/real-song/stages/S2.json", R"J(MGL 1
COMPOSITION "Fixture"
KEY C_MAJOR
TEMPO 100
)J"},
    {"ev/MG-642/real-song/stages/S6.json", R"J({"revised": {"reason": "lint.range.role_gate | 31:1 | track 'ARP' REGISTER D6..D8 leaves the range", "usable": false}})J"},
    {"ev/MG-642/real-song/summary.json", R"J({"campaign_id": "fixture"})J"},
    {"ev/MG-642/real-song/wire-claude.jsonl", R"J({"event": "dispatch", "id": "MG-642/claude#1@2026-12-02T01:00:00.000Z", "max_tokens": 8192, "model": "claude-opus-5-5", "provider": "claude", "utc": "2026-12-02T01:00:00.000Z"}
{"event": "result", "id": "MG-642/claude#1@2026-12-02T01:00:00.000Z", "input_tokens": 10, "ok": true, "output_tokens": 5, "response_model": "claude-opus-5-5", "stop_reason": "end_turn", "utc": "2026-12-02T01:00:01.000Z", "wall_ms": 1000}
)J"},
    {"registry.json", R"J({
 "schema": "fixture",
 "count": 3,
 "codes": [
  {
   "code": "lint.range.role_gate",
   "rule": "track_item",
   "severity": "error",
   "stage": "lint"
  },
  {
   "code": "mgl.parse.unexpected_token",
   "rule": "block",
   "severity": "error",
   "stage": "parse"
  },
  {
   "code": "mgl.sem.duplicate_name",
   "rule": "declaration",
   "severity": "error",
   "stage": "semantic"
  }
 ]
})J"},
    {"RESULTS.md", R"J(# P1 fixture, 2026-12-03

## Qwen (qwen/qwen3.8-27b, local)

| run | plan | calls |
|---|---|---|
| Q1 Ignition | **refused**: `mgl.sem.duplicate_name` )J" "\xC3\x97" R"J(3 (lines 9-11), after 1 repair turn | 2 |
| Q2 Long Watch | ok | 10 |

## Findings

| run | other |
)J"},
    {"sources.json", R"J({
 "schema": "midigenesis.r6.corpus_sources.v1",
 "sources": [
  {
   "id": "mg286-qwen",
   "kind": "mg286_run",
   "path": "ev/MG-286/real-qwen",
   "provider": "local",
   "date": "2026-12-02"
  },
  {
   "id": "mg642-real-song",
   "kind": "mg642_song",
   "path": "ev/MG-642/real-song",
   "date": "2026-12-03"
  },
  {
   "id": "mg201-real-client",
   "kind": "client_session",
   "path": "ev/MG-201/session.json",
   "provider": "claude",
   "date": "2026-11-30"
  }
 ]
})J"},
};

}  // namespace

std::filesystem::path makeRoot(const std::filesystem::path& root, const std::string& canary) {
    const std::string c = kCanary;
    for (const auto& [rel, base] : kFiles) {
        std::string bytes = base;
        if (canary == "cell" && rel == "ev/MG-286/real-qwen/cells.jsonl") {
            bytes = r6t::replaceAll(bytes, "(hint: track items)\"", "(hint: track items) " + c + "\"");
        } else if (canary == "stage" && rel == "ev/MG-642/real-song/stages/S1.turn1.refused.json") {
            bytes = r6t::replaceAll(bytes, "leaves the range\", \"lint.zz", "leaves the range " + c + "\", \"lint.zz");
        } else if (canary == "p1" && rel == "RESULTS.md") {
            bytes = r6t::replaceAll(bytes, "after 1 repair turn |", "after 1 repair turn " + c + " |");
        }
        r6t::writeFile(root / r6t::u8path(rel), bytes);
    }
    return root;
}

std::vector<std::string> args(const std::filesystem::path& root, const std::vector<std::string>& extra) {
    std::vector<std::string> a = {"corpus",     "taxonomy",
                                  "--root",     r6t::text(root),
                                  "--sources",  r6t::text(root / "sources.json"),
                                  "--registry", r6t::text(root / "registry.json"),
                                  "--p1",       r6t::text(root / "RESULTS.md")};
    a.insert(a.end(), extra.begin(), extra.end());
    return a;
}

}  // namespace tax
