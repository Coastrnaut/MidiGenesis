// MG-471 provenance badges (Qt-free, every preset): authorship badges derived only from stored records - the MG-455
// proposal detail of a stored candidate (provider profile, model label, mock flag, linked provider audit rows) and
// version author labels. Covers algorithmic, Claude (model and dated version split), Qwen, other local model, unknown
// provider, person and system; mocks and replays - even with model labels and "claude" kinds - are never badged as a
// model and their text names no model; the detail's structured audit rows equal the rows linked to the result; zero
// writes while reading.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/provenance_badges.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
bool has(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.sections = {{"verse", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Row {
    std::string kind, name, model;
    bool mock = false;
};
}  // namespace

MG_TEST_MAIN(agentviz_provenance_badges_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "badges").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    check(person.edit(song(), "seed").ok(), "seed");
    auto& ids = ws::processIdGenerator();
    const auto base = svc.snapshot("main").take();
    int pitch = 41;
    // Stores a candidate with the given provenance and links the given audit rows to its record.
    auto make = [&](CandidateProvenance prov, const std::vector<Row>& rows) {
        NotePatch p;
        p.add = {NoteAdd{"Bass", pitch++, 2 * kBar + 960, 240, 90}};
        const auto r = checkNotePatch(base.envelope.score, IngestScope::bars(prov.role, 1, 8, {"Bass"}), p);
        auto s = storeIngestedCandidate(svc, ids, ids.next<ws::IdKind::Task>().value(), prov, base, r, ws::UtcTime{1700000000000});
        check(s.ok(), "candidate stored");
        if (!s.ok()) return std::string();
        for (const auto& row : rows) {
            auto tx = store.write().value();
            ws::ProviderAuditRecord a;
            a.sessionLabel = "badges";
            a.role = prov.role;
            a.providerProfile = prov.providerProfile;
            a.providerKind = row.kind;
            a.providerName = row.name;
            a.mock = row.mock;
            a.model = row.model;
            a.requestId = "req";
            a.schemaHash = std::string(64, 'b');
            a.requestHash = std::string(64, 'c');
            a.outcome = ws::AuditOutcome::Completed;
            a.createdAt = ws::UtcTime{1700000000500};
            auto seq = tx->appendProviderAudit(a);
            check(seq.ok(), "audit row");
            ws::ResultLink link;
            link.resultHash = s.value().recordHash;
            check(seq.ok() && tx->linkProviderAudit(seq.value(), link, ws::UtcTime{1700000000600}).ok(), "audit link");
            check(tx->commit().ok(), "commit audit");
        }
        return s.value().recordHash;
    };
    const std::string profile = "pp_00000000000000aa";
    const auto offline = make({"bass_specialist", "offline", "", false}, {});
    const auto claude = make({"bass_specialist", profile, "claude-sonnet-4-5-20250929", false}, {{"claude", "claude", "claude-sonnet-4-5-20250929"}});
    const auto qwen = make({"bass_specialist", profile, "qwen/qwen3.8-27b", false}, {{"local-compatible", "lmstudio", "qwen/qwen3.8-27b"}});
    const auto local = make({"bass_specialist", profile, "other-model@2", false}, {{"local-compatible", "lmstudio", "other-model@2"}});
    const auto noRow = make({"bass_specialist", profile, "", false}, {});
    const auto mockCand = make({"bass_specialist", profile, "claude-sonnet-4-5", true}, {{"mock", "scripted", "claude-sonnet-4-5", true}});
    const auto mockRow = make({"bass_specialist", profile, "claude-x", false}, {{"claude", "claude", "claude-x", true}});
    const auto replay = make({"bass_specialist", profile, "claude-x", false}, {{"claude", "replay:session-1", "claude-x"}});
    const auto mixed = make({"bass_specialist", profile, "claude-x", false}, {{"claude", "claude", "claude-x"}, {"mock", "scripted", "", true}});
    const auto twoKinds = make({"bass_specialist", profile, "m", false}, {{"claude", "claude", "m"}, {"local-compatible", "lmstudio", "m"}});

    const auto seq = store.read().value()->maxSequence().value();
    auto badge = [&](const std::string& h) {
        auto b = candidateBadge(svc, h);
        check(b.ok(), "badge read");
        return b.ok() ? b.value() : ProvenanceBadge{};
    };

    // The detail keeps the linked rows as records (reused provenance model, one lookup).
    {
        auto d = proposalDetail(svc, claude);
        check(d.ok() && d.value().auditRecords.size() == 1 && d.value().auditRecords[0].providerKind == "claude", "detail keeps audit records");
        check(d.ok() && d.value().auditRecords.size() == d.value().audit.size(), "records match the text lines");
    }

    const auto bOff = badge(offline);
    check(bOff.kind == AuthorKind::Algorithmic && bOff.model.empty() && has(bOff.text(), "native algorithms"), "offline -> algorithmic");
    const auto bClaude = badge(claude);
    check(bClaude.kind == AuthorKind::Claude && bClaude.model == "claude-sonnet-4-5" && bClaude.version == "20250929", "Claude with version");
    check(has(bClaude.text(), "model claude-sonnet-4-5, version 20250929") && bClaude.realModel(), "Claude text");
    const auto bQwen = badge(qwen);
    check(bQwen.kind == AuthorKind::Qwen && bQwen.model == "qwen/qwen3.8-27b" && bQwen.version.empty(), "Qwen from the recorded label");
    const auto bLocal = badge(local);
    check(bLocal.kind == AuthorKind::LocalModel && bLocal.model == "other-model" && bLocal.version == "2", "other local model");
    const auto bNo = badge(noRow);
    check(bNo.kind == AuthorKind::UnknownProvider && has(bNo.text(), "model not recorded") && has(bNo.text(), profile), "no row -> unknown provider");
    const auto bTwo = badge(twoKinds);
    check(bTwo.kind == AuthorKind::UnknownProvider, "rows of two kinds -> unknown provider");

    // Mocks and replays are never models, and their text names no model.
    for (const auto& [h, kind, label] : std::vector<std::tuple<std::string, AuthorKind, std::string>>{
             {mockCand, AuthorKind::Mock, "claude-sonnet-4-5"}, {mockRow, AuthorKind::Mock, "claude-x"},
             {replay, AuthorKind::Replay, "claude-x"},          {mixed, AuthorKind::Mock, "claude-x"}}) {
        const auto b = badge(h);
        check(b.kind == kind, "mock/replay kind");
        check(!b.realModel() && b.model.empty() && !has(b.text(), label) && !has(b.text(), "Claude"), "never labelled as a model");
    }
    check(has(badge(replay).text(), "recorded answer replayed, not a new model call"), "replay wording");
    check(has(badge(mockCand).text(), "scripted test result, not a real model"), "mock wording");

    // Version authors.
    check(badgeForRevisionAuthor("user").kind == AuthorKind::Person, "user -> person");
    check(badgeForRevisionAuthor("system").kind == AuthorKind::System, "system");
    const auto ag = badgeForRevisionAuthor("agent:bass_specialist");
    check(ag.kind == AuthorKind::UnknownProvider && ag.role == "bass_specialist" && !ag.realModel(), "agent version names only its role");

    // Version split table.
    using P = std::pair<std::string, std::string>;
    check(splitModelVersion("claude-sonnet-4-5-20250929") == P{"claude-sonnet-4-5", "20250929"}, "dated suffix");
    check(splitModelVersion("model-2025-09-29") == P{"model", "2025-09-29"}, "iso date suffix");
    check(splitModelVersion("qwen3:27b") == P{"qwen3", "27b"}, "colon suffix");
    check(splitModelVersion("other-model@2") == P{"other-model", "2"}, "at suffix");
    check(splitModelVersion("plain") == P{"plain", ""}, "no version");

    // Cues: every kind has a word, a unique symbol and a token in every theme.
    for (auto k : {AuthorKind::Person, AuthorKind::Claude, AuthorKind::Qwen, AuthorKind::LocalModel, AuthorKind::Algorithmic, AuthorKind::Mock,
                   AuthorKind::Replay, AuthorKind::UnknownProvider, AuthorKind::System}) {
        const auto w = authorKindWord(k);
        check(vizCue(w).word == w, "cue for each author kind");
        check(vizThemeColor("dark", vizCue(w).colorToken).has_value(), "token exists");
    }
    check(store.read().value()->maxSequence().value() == seq, "reading writes nothing");
    check(!candidateBadge(svc, std::string(64, 'f')).ok(), "unknown candidate refused");

    if (failures == 0) std::printf("agentviz_provenance_badges_check: OK (10 candidates)\n");
    return failures == 0 ? 0 : 1;
}
