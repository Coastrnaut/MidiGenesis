// MG-4114: a damage message names the version and its date (specs/4114-mg-4114-damage-names-version-and-date). Scores A
// and B committed as A, B, A, B, A: A's music is used by three versions. One changed byte in A's music: the words name the
// newest of them (its number, id, date and names) and "3 versions use it"; a damaged version record is "its whole version
// record"; an unused hash "no version uses it"; an unlistable history its fixed words; a code that is not damage leaves
// the message unchanged; nothing is written. Planted: hash only (no words); these checks fail.
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <optional>
#include <string>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "pass_through_reader.h"

#define CHECK(x) do { if (!(x)) { std::printf("damage_context_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace mg::ws {

// T017: a reader that does not hold one version the history names, as a damaged file may (the memory store refuses such
// a record, so the reader hides it).
class HidingReader final : public PassThroughReader {
public:
    std::string hidden;
    Result<std::optional<RevisionRecord>> revision(const RevisionId& id) override {
        if (id.str() == hidden) return std::optional<RevisionRecord>{};
        return in->revision(id);
    }
};
class HidingStore final : public WorkspaceStore {
public:
    MemoryWorkspaceStore inner;
    std::string hidden;
    Result<std::unique_ptr<StoreReader>> read() override {
        auto r = inner.read();
        if (!r.ok() || hidden.empty()) return r;
        auto h = std::make_unique<HidingReader>();
        h->in = std::move(r).take();
        h->hidden = hidden;
        return std::unique_ptr<StoreReader>(std::move(h));
    }
    Result<std::unique_ptr<StoreTransaction>> write() override { return inner.write(); }
    bool readOnly() const override { return inner.readOnly(); }
};

}  // namespace mg::ws


namespace {
using namespace mg;

Composition song(int pitch) {
    Composition c;
    c.title = "damage";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    for (int beat = 0; beat < 8; ++beat) lead.notes.push_back({c.allocateId(), beat * 480, 400, pitch + beat % 3, 90});
    c.tracks = {lead};
    return c;
}

bool commit(ws::WorkspaceService& svc, int pitch) {
    auto head = svc.snapshot("main").value();
    ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song(pitch)).value(), ws::ChangeKind::ManualEdit, "edit", "edit", {}};
    return svc.commit(req, ws::Actor::user()).ok();
}

std::string dateOf(ws::UtcTime t) {
    const std::string s = ws::formatUtc(t);
    return s.substr(0, 10) + " " + s.substr(11, 8);
}

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// Amendment 001: a tool may refuse in its result and not as an error, as chart.patch does. Damage named there is withheld too, a
// refusal without damage is answered as it is.
int refusalInAResult() {
    const std::string damage = "ws.envelope.missing: component 'plan' is missing";
    for (const std::string& said : {damage, std::string("chart.patch.block: the block has no such row")}) {
        mcp::ToolRegistry tools;
        mcp::ToolSpec spec;
        spec.name = "chart.refuses";
        spec.title = "Refuses";
        spec.description = "Stand-in that refuses in its result.";
        spec.inputSchema = Json::parse(R"({"type":"object","additionalProperties":false,"properties":{}})").value();
        spec.outputSchema = Json::parse(R"({"type":"object","properties":{"verdict":{"type":"string"},"refusals":{"type":"array","items":{"type":"object"}}}})").value();
        spec.capabilities = {"mgl.read"};
        spec.handler = [&said](const Json&, mcp::ToolContext&) {
            mcp::ToolOutcome o;
            Json reason = Json::object();
            reason["code"] = Json("chart.patch.refused");
            reason["message"] = Json(said);
            Json reasons = Json::array();
            reasons.push(std::move(reason));
            o.structured = Json::object();
            o.structured["verdict"] = Json("refused");
            o.structured["refusals"] = std::move(reasons);
            return o;
        };
        const Status added = tools.add(std::move(spec));
        if (!added.ok()) std::printf("%s\n", added.error().message.c_str());
        CHECK(added.ok());
        mcp::ToolContext ctx;
        const auto answer = tools.call("chart.refuses", Json::object(), ctx);
        CHECK(answer);
        if (said == damage) {
            CHECK(answer->isError && answer->text == "private.refused: This isn't available for this song. " + ws::damagedSongAdvice());
            CHECK(answer->structured.dump().find("ws.envelope") == std::string::npos);
            CHECK(answer->withheld.find(damage) != std::string::npos);  // the words for the person's log
        } else {
            CHECK(!answer->isError && answer->withheld.empty() && answer->structured.dump().find(said) != std::string::npos);
        }
    }
    return 0;
}

int run() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "damage");
    CHECK(created.ok());
    ws::WorkspaceService svc = std::move(created).take();
    for (int pitch : {60, 67, 60, 67, 60}) CHECK(commit(svc, pitch));
    const ws::Snapshot head = svc.snapshot("main").value();
    CHECK(svc.nameVersion(head.revision.id.str(), "Chorus", ws::Actor::user()).ok());
    CHECK(svc.nameVersion(head.revision.id.str(), "Final", ws::Actor::user()).ok());
    CHECK(svc.createBranch("idea", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    const auto draft = svc.checkpoint("idea", ws::CheckpointReason::Timer, "a draft", ws::Actor::user());
    CHECK(draft.ok() && svc.checkpointKeepingDraft("idea", ws::CheckpointReason::Stage, ws::Actor::user()).ok());
    const std::string music = head.revision.scoreHash;
    const std::uint64_t maxBefore = store.read().value()->maxSequence().value();
    const std::size_t eventsBefore = store.read().value()->events(100000).value().size();

    CHECK(store.corruptBlobForTest(music, "not the music"));
    const std::string message = "blob " + music + " does not match its hash";
    const std::string named = ws::withDamageContext(store, "ws.blob.corrupt", message);
    std::printf("%s\n", named.c_str());
    // AC-3: the existing text first, unchanged
    CHECK(named.rfind(message + "; ", 0) == 0);
    // AC-1 and AC-2: the newest version using it, its date, names and part; the count
    const std::string expected = "version #" + std::to_string(head.revision.sequence) + " (" + head.revision.id.str() + ") of " +
                                 dateOf(head.revision.createdAt) + " UTC, named 'Chorus', 'Final', its music; 3 versions use it (newest named)";
    CHECK(named == message + "; " + expected);

    const ws::DamageContext ctx = ws::damageContext(store, music);
    CHECK(ctx.listed && ctx.versions == 3 && ctx.part == "music" && ctx.newest && ctx.newest->id.str() == head.revision.id.str());

    // U1: a damaged version record
    const ws::DamageContext env = ws::damageContext(store, head.revision.envelopeHash);
    CHECK(env.part == "whole version record");
    CHECK(has(ws::damageWords(env), "its whole version record"));
    // an object no version uses
    const std::string unused(64, 'a');
    CHECK(ws::withDamageContext(store, "ws.blob.corrupt", "ws.blob.corrupt " + unused) == "ws.blob.corrupt " + unused + "; no version uses it");
    // MG-4743: a part that is in no version but is a draft: its branch, time and first record, also when a pause named it again
    CHECK(ws::damageWords(ws::damageContext(store, *draft.value().draftHash)) ==
          "a saved draft of branch 'idea' of " + dateOf(draft.value().createdAt) + " UTC (" + draft.value().id.str() +
              "), in no version; it can hold the song text, the brief and the composer session");
    // U2: the versions could not be listed
    ws::DamageContext unlisted;
    unlisted.listed = false;
    CHECK(ws::damageWords(unlisted) == "the versions using it could not be listed");
    // T017: a version the history names but the store does not hold: the list is incomplete ("could not be listed"),
    // never a count or a newest version taken from the versions that are there
    {
        ws::HidingStore lost;
        auto made = ws::WorkspaceService::create(lost, "lost");
        CHECK(made.ok());
        ws::WorkspaceService lsvc = std::move(made).take();
        CHECK(commit(lsvc, 60));
        CHECK(commit(lsvc, 67));
        const ws::Snapshot lhead = lsvc.snapshot("main").value();
        CHECK(!lhead.revision.parents.empty());
        const std::string lostMusic = lhead.revision.scoreHash;
        CHECK(ws::damageContext(lost, lostMusic).listed);  // every version held: listed
        lost.hidden = lhead.revision.parents.front().str();
        CHECK(!ws::damageContext(lost, lostMusic).listed);
        CHECK(ws::withDamageContext(lost, "ws.blob.corrupt", "ws.blob.corrupt " + lostMusic) ==
              "ws.blob.corrupt " + lostMusic + "; the versions using it could not be listed");
    }
    // not damage: unchanged; damage without a hash: unchanged
    CHECK(ws::withDamageContext(store, "ws.service.stale", message) == message);
    CHECK(ws::withDamageContext(store, "ws.envelope.plan", "the plan is missing") == "the plan is missing");
    // Amendment 001: what an AI is not told; the refusals of its own change stay readable.
    CHECK(ws::tellsStoredDamage("ws.blob.corrupt: blob does not match its hash"));
    CHECK(ws::tellsStoredDamage("candidate.record: ws.envelope.missing: component 'plan' is missing"));
    CHECK(!ws::tellsStoredDamage("ws.blob.too_large: blob exceeds 64 MiB") && !ws::tellsStoredDamage("ws.envelope.locked: the edit changes locked material"));
    CHECK(!ws::tellsStoredDamage("ws.envelope.plan_state: a plan is present exactly when the plan state is attached or detached"));
    CHECK(ws::isDamageCode("ws.blob.corrupt") && ws::isDamageCode("ws.envelope.state") && !ws::isDamageCode("ws.store.corrupt"));
    // FR-004: only fixed words, ids, numbers, the date and the person's names (no note or score text)
    CHECK(!has(named, "Lead") && !has(named, "not the music"));
    // FR-005: nothing written
    CHECK(store.read().value()->maxSequence().value() == maxBefore);
    CHECK(store.read().value()->events(100000).value().size() == eventsBefore);
    // Edge case (T014): a version without a name, the only one using its music: no name part, no count
    {
        ws::MemoryWorkspaceStore one;
        auto made = ws::WorkspaceService::create(one, "damage");
        CHECK(made.ok());
        ws::WorkspaceService s1 = std::move(made).take();
        CHECK(commit(s1, 72));
        const ws::Snapshot h1 = s1.snapshot("main").value();
        CHECK(one.corruptBlobForTest(h1.revision.scoreHash, "not the music"));
        const std::string m1 = "blob " + h1.revision.scoreHash + " does not match its hash";
        CHECK(ws::withDamageContext(one, "ws.blob.corrupt", m1) == m1 + "; version #" + std::to_string(h1.revision.sequence) + " (" +
                                                                       h1.revision.id.str() + ") of " + dateOf(h1.revision.createdAt) + " UTC, its music");
    }
    if (refusalInAResult() != 0) return 1;
    std::printf("damage_context_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(damage_context_check) { return run(); }
