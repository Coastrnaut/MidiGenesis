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

#define CHECK(x) do { if (!(x)) { std::printf("damage_context_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace mg::ws {

// T017: a reader that does not hold one version the history names, as a damaged file may (the memory store refuses such
// a record, so the reader hides it).
class HidingReader final : public StoreReader {
public:
    std::unique_ptr<StoreReader> in;
    std::string hidden;
    Result<std::optional<WorkspaceRecord>> workspace() override { return in->workspace(); }
    Result<std::vector<BranchRecord>> branches() override { return in->branches(); }
    Status whole() override { return in->whole(); }
    Result<std::optional<RevisionRecord>> revision(const RevisionId& id) override {
        if (id.str() == hidden) return std::optional<RevisionRecord>{};
        return in->revision(id);
    }
    Result<std::optional<CheckpointRecord>> latestCheckpoint(const BranchId& branch) override { return in->latestCheckpoint(branch); }
    Result<std::uint64_t> maxSequence() override { return in->maxSequence(); }
    Result<std::vector<EventRecord>> events(std::size_t limit) override { return in->events(limit); }
    const BlobStore& blobs() override { return in->blobs(); }
    Result<std::optional<WorkspaceSessionRecord>> session(const SessionId& id) override { return in->session(id); }
    Result<std::optional<TaskRecord>> task(const TaskId& id) override { return in->task(id); }
    Result<std::optional<CandidateRecord>> candidate(const CandidateId& id) override { return in->candidate(id); }
    Result<std::optional<ProposalRecord>> proposal(const ProposalId& id) override { return in->proposal(id); }
    Result<std::vector<DecisionRecord>> decisions(std::size_t limit) override { return in->decisions(limit); }
    Result<std::optional<AttemptRecord>> attempt(const AttemptId& id) override { return in->attempt(id); }
    Result<std::vector<AttemptRecord>> attempts(std::optional<DispatchState> state, std::size_t limit) override { return in->attempts(state, limit); }
    Result<std::optional<CandidateRecord>> candidateForAttempt(const AttemptId& id) override { return in->candidateForAttempt(id); }
    Result<std::vector<ProposalRecord>> proposals(std::optional<ProposalStatus> status, std::size_t limit) override { return in->proposals(status, limit); }
    Result<std::optional<JournalEntry>> journalEntry(const AttemptId& attempt) override { return in->journalEntry(attempt); }
    Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) override { return in->attemptsForSession(session); }
    Result<std::optional<ProviderBudgetRecord>> providerBudget(const BudgetId& id) override { return in->providerBudget(id); }
    Result<std::optional<ProviderBudgetRecord>> sessionBudget(std::string_view sessionLabel) override { return in->sessionBudget(sessionLabel); }
    Result<std::vector<ProviderBudgetRecord>> roleBudgets(const BudgetId& session) override { return in->roleBudgets(session); }
    Result<std::vector<ProviderBudgetRecord>> sessionBudgets() override { return in->sessionBudgets(); }
    Result<std::optional<ProviderAttemptRecord>> providerAttempt(const ProviderAttemptId& id) override { return in->providerAttempt(id); }
    Result<std::vector<ProviderAttemptRecord>> providerAttempts(const BudgetId& session) override { return in->providerAttempts(session); }
    Result<std::vector<ProviderAttemptRecord>> openProviderAttempts() override { return in->openProviderAttempts(); }
    Result<std::optional<ProviderAuditRecord>> providerAudit(std::int64_t seq) override { return in->providerAudit(seq); }
    Result<std::vector<ProviderAuditRecord>> providerAuditEntries(std::size_t limit) override { return in->providerAuditEntries(limit); }
    Result<std::vector<ProviderAuditRecord>> providerAuditForSession(std::string_view sessionLabel) override { return in->providerAuditForSession(sessionLabel); }
    Result<std::vector<ProviderAuditRecord>> providerAuditForResult(std::string_view resultHash) override { return in->providerAuditForResult(resultHash); }
    Result<bool> candidateExists(const CandidateId& id) override { return in->candidateExists(id); }
    Result<std::optional<TranscriptSettingsRecord>> transcriptSettings() override { return in->transcriptSettings(); }
    Result<std::optional<ProviderTranscriptRecord>> transcript(std::int64_t seq) override { return in->transcript(seq); }
    Result<std::optional<TranscriptInfo>> transcriptForAudit(std::int64_t auditSeq) override { return in->transcriptForAudit(auditSeq); }
    Result<std::vector<TranscriptInfo>> transcriptList() override { return in->transcriptList(); }
    Result<std::vector<std::int64_t>> expiredTranscripts(UtcTime now) override { return in->expiredTranscripts(now); }
    Result<std::vector<WorkspaceSessionRecord>> sessions() override { return in->sessions(); }
    Result<std::vector<TaskRecord>> tasks(const SessionId& session) override { return in->tasks(session); }
    Result<std::vector<TaskDependencyRow>> taskDependencies(const SessionId& session) override { return in->taskDependencies(session); }
    Result<std::vector<EventRecord>> eventsFor(std::string_view subject) override { return in->eventsFor(subject); }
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
