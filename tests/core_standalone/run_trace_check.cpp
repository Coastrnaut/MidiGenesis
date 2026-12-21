// MG-2538: the trace of a run against tables written by hand, and the retry table of the guide against both retry rules.
//   mg_core_tests run_trace_check trace DIR     histories on the memory store (mocks only), first copy of a result kept
//   mg_core_tests run_trace_check retry GUIDE   every row of the table in docs/guides/ai-composer.md
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/orchestration/fullsong_records.h"
#include "midigenesis/orchestration/run_trace.h"
#include "resume_routing_scenario.h"

namespace {

using namespace mg;
using namespace mg::ws;
namespace fs = std::filesystem;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }
}

std::string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

// The labels of one step, as a person writes them down.
struct Row {
    std::string role;
    bool sent;
    std::string answer;
    bool candidate, applied;
    int duplicateOf;
    bool unknown;
};

// Rows of the table that the trace does not match, as text; empty: all match.
std::string differences(const orch::RunTrace& t, const std::vector<Row>& table, int resumeAt, bool recovered) {
    std::string out;
    if (t.steps.size() != table.size()) out += "steps " + std::to_string(t.steps.size()) + "; ";
    for (std::size_t i = 0; i < std::min(t.steps.size(), table.size()); ++i) {
        const auto& s = t.steps[i];
        const Row& r = table[i];
        if (s.number != static_cast<int>(i) + 1 || s.role != r.role || s.sent != r.sent || s.answer != r.answer || s.candidate.empty() == r.candidate ||
            s.applied.empty() == r.applied || s.duplicateOf != r.duplicateOf || s.unknown != r.unknown)
            out += "step " + std::to_string(i + 1) + "; ";
    }
    if (t.resumeAt != resumeAt) out += "resume at " + std::to_string(t.resumeAt) + "; ";
    if (t.recovered != recovered) out += "recovered; ";
    return out;
}

TaskId addTask(WorkspaceStore& store, const SessionId& session, const RevisionId& base, const std::string& role) {
    TaskRecord t;
    t.id = processIdGenerator().next<IdKind::Task>().value();
    t.session = session;
    t.role = role;
    t.baseRevision = base;
    t.providerProfile = "pp_00112233aabbccdd";
    t.createdAt = t.updatedAt = utcNow();
    auto tx = std::move(store.write()).take();
    check(tx->insertTask(t).ok() && tx->commit().ok(), "task " + role);
    return t.id;
}

IntentInput intent(const TaskId& task, char digit) {
    IntentInput in;
    in.task = task;
    in.requestDigest = std::string(64, digit);
    in.reserveMicros = 10;
    return in;
}

std::size_t versions(WorkspaceStore& store) { return WorkspaceService::open(store).value().history("main", 1000).value().size(); }

// One answered request whose candidate the person applies; applying it a second time must not make another version.
void applyMelody(WorkspaceStore& store, const TaskId& task) {
    RequestJournal journal(store);
    auto i = journal.recordIntent(intent(task, 'a'));
    check(i.ok() && journal.beginDispatch(i->attempt).ok(), "melody request sent");
    Composition c;
    c.title = "Trace";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = 64;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    ReceiptInput in;
    in.attempt = i->attempt;
    in.proposed = envelopeFromScore(c).value();
    in.usage = Usage{true, 1, 1, 1};
    auto receipt = journal.recordReceipt(in);
    check(receipt.ok(), "melody answer stored");
    if (!receipt.ok()) return;
    auto song = WorkspaceService::open(store).value();
    const std::size_t before = versions(store);
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = song.snapshot("main")->token.str();
    r.proposed = in.proposed;
    r.kind = ChangeKind::Approval;
    r.reason = "accepted";
    r.decision = DecisionInput{DecisionKind::Approve, receipt->proposal, "accepted"};
    auto first = song.commit(r, Actor::user());
    check(first.ok(), "the answer is applied: " + (first.ok() ? std::string() : first.error().code + " " + first.error().message));
    auto again = song.commit(r, Actor::user());
    check(!again.ok(), "applying it again with the same base is refused");
    r.baseToken = song.snapshot("main")->token.str();
    again = song.commit(r, Actor::user());
    check(!again.ok(), "applying it again on the new version is refused");
    check(versions(store) == before + 1, "one version for one answer");
}

// Sent, the process ended, the person orders a second send that fails.
void harmonyUnknown(WorkspaceStore& store, const TaskId& task) {
    RequestJournal journal(store);
    const std::size_t before = versions(store);
    auto i = journal.recordIntent(intent(task, 'b'));
    check(i.ok() && journal.beginDispatch(i->attempt).ok(), "harmony request sent");
    check(journal.recover().ok(), "restart");
    auto pending = journal.pendingDecisions(10);
    check(pending.ok() && pending->size() == 1 && pending->front().outcome == Outcome::Unknown, "the outcome is typed as unknown");
    check(!journal.beginDispatch(i->attempt).ok(), "the unknown request cannot be sent again as it is");
    check(versions(store) == before, "an unknown outcome changes no version");
    ResolveOptions yes;
    yes.acknowledgePossibleDuplicateCharge = true;
    auto retry = journal.resolve(i->attempt, Resolution::Retry, Actor::user(), yes);
    check(retry.ok() && retry->retryAttempt && journal.beginDispatch(*retry->retryAttempt).ok(), "the person orders a second send");
    if (retry.ok() && retry->retryAttempt) check(journal.recordFailure(*retry->retryAttempt, "http.400", Usage{true, 1, 0, 1}).ok(), "it fails");
    check(versions(store) == before, "a failed request changes no version");
}

void finishedLoop(WorkspaceStore& store, const TaskId& task) {
    resume_routing::ToolCounts counts;
    const auto tools = resume_routing::loopTools(counts);
    resume_routing::LoopMock mock("mock:trace");
    auto done = runDurableToolLoop(store, task, "bass-1", mock, resume_routing::loopRequest(), tools, resume_routing::loopOptions());
    check(done.ok() && done->result.ok && mock.calls == 3, "the tool loop finishes");
}

int trace(const fs::path& dir) {
    const std::vector<Row> loop = {{"bass", true, "complete", false, false, 0, false},
                                   {"bass", true, "complete", false, false, 0, false},
                                   {"bass", true, "complete", false, false, 0, false}};
    {  // the whole history
        MemoryWorkspaceStore store;
        resume_routing::Ids ids;
        check(resume_routing::setup(store, ids).empty(), "setup");
        const RevisionId base = WorkspaceService::open(store).value().snapshot("main")->revision.id;
        const TaskId harmony = addTask(store, ids.session, base, "harmony");
        const TaskId bass = addTask(store, ids.session, base, "bass");
        addTask(store, ids.session, base, "drums");
        applyMelody(store, ids.task);
        harmonyUnknown(store, harmony);
        finishedLoop(store, bass);
        const auto stored = store.read().value()->events(100000)->size();
        auto t = orch::runTrace(store);
        check(t.ok(), "trace");
        if (!t.ok()) return 1;
        std::printf("%s", orch::runTraceText(t.value()).c_str());
        check(store.read().value()->events(100000)->size() == stored, "asking writes nothing");
        std::vector<Row> table = {{"melody", true, "complete", true, true, 0, false},
                                  {"harmony", true, "none", false, false, 0, true},
                                  {"harmony", true, "complete", false, false, 2, false}};
        table.insert(table.end(), loop.begin(), loop.end());
        table.push_back({"drums", false, "none", false, false, 0, false});
        const std::string wrong = differences(t.value(), table, 3, false);
        check(wrong.empty(), "the history: " + wrong);
        // planted wrong answers
        auto planted = [&](const char* what, const std::function<void(orch::RunTrace&)>& change) {
            orch::RunTrace bad = t.value();
            change(bad);
            check(!differences(bad, table, 3, false).empty(), std::string("planted and not found: ") + what);
        };
        planted("unknown shown as answered", [](orch::RunTrace& b) { b.steps[1].unknown = false, b.steps[1].answer = "complete"; });
        planted("applied version missing", [](orch::RunTrace& b) { b.steps[0].applied.clear(); });
        planted("duplicate not marked", [](orch::RunTrace& b) { b.steps[2].duplicateOf = 0; });
        planted("other role", [](orch::RunTrace& b) { b.steps[2].role = "melody"; });
        planted("later place to go on", [](orch::RunTrace& b) { b.resumeAt = 6; });
        const std::string json = orch::runTraceJson(t.value()).dump();
        check(json.find(resume_routing::kPrompt) == std::string::npos && json.find("Proposal staged") == std::string::npos,
              "no request or answer text in the trace");
    }
    {  // a finished loop alone is not a recovered run
        MemoryWorkspaceStore store;
        resume_routing::Ids ids;
        check(resume_routing::setup(store, ids).empty(), "setup");
        finishedLoop(store, ids.task);
        auto t = orch::runTrace(store);
        std::vector<Row> table = loop;
        for (auto& r : table) r.role = "melody";
        check(t.ok() && differences(t.value(), table, 3, false).empty(), "a finished loop without a version is not recovery");
        if (t.ok()) {
            auto bad = t.value();
            bad.recovered = true;
            check(!differences(bad, table, 3, false).empty(), "planted and not found: loop success taken as recovery");
        }
    }
    {  // applied: recovered
        MemoryWorkspaceStore store;
        resume_routing::Ids ids;
        check(resume_routing::setup(store, ids).empty(), "setup");
        applyMelody(store, ids.task);
        auto t = orch::runTrace(store);
        check(t.ok() && differences(t.value(), {{"melody", true, "complete", true, true, 0, false}}, 0, true).empty(), "an applied answer is recovery");
    }
    {  // abandoned: unknown stays, but it is not the place to go on
        MemoryWorkspaceStore store;
        resume_routing::Ids ids;
        check(resume_routing::setup(store, ids).empty(), "setup");
        RequestJournal journal(store);
        auto i = journal.recordIntent(intent(ids.task, 'c'));
        check(i.ok() && journal.beginDispatch(i->attempt).ok() && journal.recover().ok(), "unknown request");
        check(journal.resolve(i->attempt, Resolution::Abandon, Actor::user()).ok(), "abandoned");
        auto t = orch::runTrace(store);
        check(t.ok() && t->steps.size() == 1 && t->steps[0].abandoned && t->steps[0].unknown && t->resumeAt == 0, "an abandoned request");
    }
    // the end of a run is written again: the first copy stays as it was
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const fs::path result = dir / "result.json";
    auto finish = [&](const std::string& text) { return orch::rotateExisting(result).ok() && orch::appendBytes(result, text).ok(); };
    check(finish("{\"run\":1}\n") && finish("{\"run\":2}\n") && finish("{\"run\":3}\n"), "the end of the run is written three times");
    check(read(dir / "result-1.json") == "{\"run\":1}\n" && read(dir / "result-2.json") == "{\"run\":2}\n" && read(result) == "{\"run\":3}\n",
          "every earlier copy is kept unchanged");
    return 0;
}

// ---------------- the two retry rules ----------------

struct Rules {
    std::string inside, stored;
    bool operator==(const Rules&) const = default;
};

std::map<std::string, Rules> tableOf(const std::string& guide) {
    std::map<std::string, Rules> out;
    const auto from = guide.find("<!-- retry-rules -->"), to = guide.find("<!-- /retry-rules -->");
    if (from == std::string::npos || to == std::string::npos) return out;
    std::size_t at = from;
    while ((at = guide.find("| `", at)) != std::string::npos && at < to) {
        const auto a = at + 3, b = guide.find("` | ", a), c = guide.find(" | ", b + 4), d = guide.find(" |", c + 3);
        const std::string kind = guide.substr(a, b - a);
        check(!out.count(kind), "two rows for " + kind);
        out[kind] = {guide.substr(b + 4, c - b - 4), guide.substr(c + 3, d - c - 3)};
        at = d;
    }
    return out;
}

std::map<std::string, Rules> behaviour() {
    std::map<std::string, Rules> out;
    for (int k = static_cast<int>(ai::FailureKind::Offline); k <= static_cast<int>(ai::FailureKind::ContextExhausted); ++k) {
        const auto kind = static_cast<ai::FailureKind>(k);
        const int http = kind == ai::FailureKind::RateLimited ? 429 : kind == ai::FailureKind::Overloaded ? 529 : kind == ai::FailureKind::ServerError ? 503 : 0;
        const auto f = ai::makeFailure(kind, "test.failure", "planned", http);
        const auto action = decideRetryAction(classifyFailure(f).cls, 1, RetryLimits{});
        out[ai::failureKindName(kind)] = {ai::decideRetry(ai::resilientRetryPolicy(), f, 0).retry ? "repeats" : "no", std::string(retryActionName(action))};
    }
    return out;
}

int retry(const fs::path& guide) {
    const auto table = tableOf(read(guide)), real = behaviour();
    check(table.size() == real.size() && real.size() == 21, "one row per kind of failure: " + std::to_string(table.size()));
    for (const auto& [kind, rules] : real) {
        const auto row = table.find(kind);
        check(row != table.end() && row->second == rules, kind + " does " + rules.inside + " / " + rules.stored);
    }
    auto planted = table;
    planted["timeout"].stored = "retry_now";
    check(planted != real, "a planted wrong row is found");
    const auto dns = classifyFailure(ai::makeFailure(ai::FailureKind::PolicyRefused, "net.dns_failed", "no such host"));
    check(dns.provenUnsent && decideRetryAction(dns.cls, 1, RetryLimits{}) == RetryAction::RetryNow, "only a host name that was not found is repeated");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(run_trace_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (argc != 3 || (mode != "trace" && mode != "retry")) {
        std::fprintf(stderr, "usage: run_trace_check trace DIR | retry GUIDE\n");
        return 2;
    }
    if (mode == "trace") trace(pathFromUtf8(argv[2]));
    else retry(pathFromUtf8(argv[2]));
    if (failures) return 1;
    std::printf("run_trace_check: %s OK\n", mode.c_str());
    return 0;
}
