// MG-3609: the read-only MCP tool memory.check (clients show it as memory_check): may this question run on this title
// under the 9A rotation rule? The same decision as `midigenesis memory check`. The memory root is fixed by the server
// (midigenesis_mcp --memory-root DIR, which sets MG_ROOT in the server process, else MG_ROOT), never by the client; the tool replays the journal and writes
// nothing. Qt-free, offline. Spec: specs/3609-mg-3609-title-memory/spec.md.
#include <string>

#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/workspace/title_memory.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;

ToolOutcome memoryCheck(const Json& a, ToolContext&) {
    // The server's own root: midigenesis_mcp --memory-root DIR sets MG_ROOT in the server process at start.
    auto root = memory::resolveRoot("");
    if (!root.ok()) return fail("mcp.memory.unavailable", "this server has no memory root (start it with --memory-root DIR or MG_ROOT)", "");
    memory::CheckRequest r;
    r.title = a["title"].asString();
    r.question = a["question"].asString();
    r.parent = {a["parent_source_sha256"].asString(), a["parent_midi_sha256"].asString()};
    r.evidence = a["evidence_sha256"].asString();
    r.followUp = a["follow_up"].asBool();
    r.observation = a["observation"].asString();
    r.attempt = a["attempt"].asString();
    auto s = memory::Store(root.value()).load();
    if (!s.ok()) return fail("mcp.memory.read", "the memory journal cannot be read: " + s.error().code, "");
    return ok(memory::decisionJson(memory::check(s.value(), r)));
}

}  // namespace

void registerMemoryTools(ToolRegistry& r) {
    addTool(r, "memory.check", "Check a question against the title memory (9A)",
            "Asks the per-title controller memory whether a question may run on a title (MGChart 9A and 10A). The title is "
            "found by the parent's source and credited-MIDI SHA-256 digests (the trusted original or a recorded private "
            "step), so a renamed or branched attempt maps to the same record. Returns allowed (as primary, follow_up or "
            "reopen), resume (the question is still open; completion work is not a new trial) or refused with a code: "
            "memory.repeat_closed names the prior route, memory.rotate means the one follow-up is spent, a new evidence "
            "digest reopens a closed question. The memory root is the server's own; read only, changes nothing. Returns the "
            "earlier question, observation and reason in full.",
            parse(R"J({"type":"object","additionalProperties":false,"required":["question","parent_source_sha256","parent_midi_sha256"],"properties":{
              "title":{"type":"string","maxLength":128,"description":"title id; optional, the parent digests decide"},
              "question":{"type":"string","minLength":1,"maxLength":4096,"description":"the declared question"},
              "parent_source_sha256":{"type":"string","maxLength":64,"pattern":"^[0-9a-f]{64}$","description":"parent chart source SHA-256"},
              "parent_midi_sha256":{"type":"string","maxLength":64,"pattern":"^[0-9a-f]{64}$","description":"parent credited MIDI SHA-256"},
              "evidence_sha256":{"type":"string","maxLength":64,"pattern":"^[0-9a-f]{64}$","description":"a declared new input digest (reopens)"},
              "follow_up":{"type":"boolean","description":"this is the one follow-up after zero gain"},
              "observation":{"type":"string","maxLength":4096,"description":"the observation from the first result the follow-up tests"},
              "attempt":{"type":"string","maxLength":128,"description":"attempt name (never identity)"}}})J"),
            parse(R"J({"type":"object","required":["schema","decision","code","message","title","as","route","epoch"],"properties":{
              "schema":{"type":"string"},"decision":{"type":"string","enum":["allowed","resume","refused"]},"code":{"type":"string"},
              "message":{"type":"string"},"title":{"type":"string"},"resolved_by":{"type":"string"},"renamed_from":{"type":"string"},
              "as":{"type":"string"},"route":{"type":"string"},"epoch":{"type":"integer"},"prior":{"type":"object","description":"the prior route named by the decision (empty when none)"}}})J"),
            {"catalog.read"}, SideEffect::ReadOnly, memoryCheck);
}

}  // namespace mg::mcp
