// Qt-free check of the MG-4207 session record pieces (links only mg_core). Each check names the fault it catches.
// Uses a TEST-ONLY cipher (byte flip plus a tag, scheme "test-only-v1"); it is not encryption and proves only the rules.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <memory>

#include "midigenesis/ai/audit.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/transcripts.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace ai = mg::ai;

const std::string kPath = "C:/" "Users/someone/song.mid";   // split so no real-looking path sits in the source
const std::string kMail = "someone" "@example.com";
const std::string kAccount = "Zoltanberg";                  // named as a personal term, as the studio's account name is

ai::PrivacyPolicy policyNamingTheAccount() {
    ai::PrivacyPolicy p;
    p.personalTerms = {kAccount};
    return p;
}

class TestOnlyCipher : public TranscriptCipher {
public:
    std::string scheme() const override { return "test-only-v1"; }
    mg::Result<std::string> protect(std::string_view p) override {
        std::string out = "TEST";
        for (char c : p) out.push_back(static_cast<char>(static_cast<unsigned char>(c) ^ 0x5a));
        return out;
    }
    mg::Result<std::string> unprotect(std::string_view c) override {
        if (c.substr(0, 4) != "TEST") return mg::Result<std::string>::fail("transcript.decrypt_failed", "not a test blob");
        std::string out;
        for (char ch : c.substr(4)) out.push_back(static_cast<char>(static_cast<unsigned char>(ch) ^ 0x5a));
        return out;
    }
};

class ScriptedProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:mg4207"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "Placed the notes for " + kAccount + ".";
        r.providerName = name();
        r.isMock = true;
        r.model = "model-under-test";
        r.stopReason = ai::StopReason::ToolUse;
        r.toolCalls.push_back(ai::ToolCall{"call_1", "place_notes", mg::Json(mg::JsonObject{{"file", mg::Json(kPath)}, {"note", mg::Json("C4")}})});
        r.usage.inputTokens = 5;
        r.usage.outputTokens = 3;
        r.usage.reported = true;
        return r;
    }
};

class FailingPort : public ProviderAuditPort {
public:
    mg::Result<std::int64_t> append(const ProviderAuditRecord&) override {
        return mg::Result<std::int64_t>::fail("ws.store.closed", "planted: the song store is not available");
    }
};

ai::StructuredRequest plantedRequest() {
    ai::StructuredRequest r;
    r.model = "model-under-test";
    r.system = "system";
    r.turns.push_back(ai::ChatTurn{"user", "Write to " + kMail + " about " + kPath + ", signed " + kAccount, {}, {}});
    ai::ChatTurn assistant{"assistant", "", {}, {}};
    assistant.toolCalls.push_back(ai::ToolCall{"call_0", "read_song", mg::Json(mg::JsonObject{{"path", mg::Json(kPath)}})});
    r.turns.push_back(assistant);
    ai::ChatTurn result{"user", "", {}, {}};
    result.toolResults.push_back(ai::ToolResult{"call_0", "owner " + kMail, false});
    r.turns.push_back(result);
    return r;
}

bool holdsNoPlanted(const std::string& s) {
    return s.find(kPath) == std::string::npos && s.find(kMail) == std::string::npos && s.find(kAccount) == std::string::npos;
}

ProviderAuditRecord row(const std::string& label) {
    ProviderAuditRecord e;
    e.sessionLabel = label;
    e.role = "composer_session";
    e.providerProfile = "prof";
    e.providerName = "mock";
    e.providerKind = "offline";
    e.model = "m";
    e.schemaHash = e.requestHash = std::string(64, 'a');
    e.responseHash = std::string(64, 'b');
    e.outcome = AuditOutcome::Completed;
    e.createdAt = utcNow();
    return e;
}

std::shared_ptr<WorkspaceStore> borrowed(WorkspaceStore& s) { return std::shared_ptr<WorkspaceStore>(&s, [](WorkspaceStore*) {}); }

// Fault: the builder was private to RecordingProvider, so the song would get a copy redacted some other way (or not).
int keptTextIsRedactedAndAnswerHasToolLines() {
    ScriptedProvider p;
    const auto req = plantedRequest();
    const auto resp = p.send(req);
    const auto t = ai::keptTranscript(req, resp, policyNamingTheAccount());
    const std::string answer = ai::keptAnswerText(t);
    CHECK(holdsNoPlanted(t.request));
    CHECK(holdsNoPlanted(answer));
    CHECK(t.request.find("tool_call read_song call_0") != std::string::npos);
    CHECK(t.request.find("tool_result call_0") != std::string::npos);
    CHECK(answer.find("Placed the notes for") == 0);
    CHECK(answer.find("tool_call place_notes call_1: ") != std::string::npos);
    CHECK(answer.find("C4") != std::string::npos);  // the music stays
    // MG-4260 FR-033: an answer that broke off is kept as far as it came, redacted, and a replay doesn't serve it as an answer.
    ai::StructuredResponse broken;
    broken.failure = ai::makeFailure(ai::FailureKind::MalformedResponse, "stream.incomplete", "ended early");
    broken.refusedText = "CHART v1 for " + kMail;
    const auto part = ai::keptTranscript(req, broken, policyNamingTheAccount());
    CHECK(part.responseText.empty());
    CHECK(ai::keptAnswerText(part).find("CHART v1 for ") == 0 && holdsNoPlanted(ai::keptAnswerText(part)));
    // Fault: an exchange with no text at all still gets an (empty) transcript.
    CHECK(ai::exchangeHasText(req, resp));
    ai::StructuredRequest bare;
    bare.turns.push_back(ai::ChatTurn{"user", "", {}, {}});
    ai::StructuredResponse refused;  // refused before anything was answered
    CHECK(!ai::exchangeHasText(bare, refused));
    CHECK(ai::exchangeHasText(bare, resp));
    return 0;
}

// Fault: no hook, so nothing reaches the song's transcripts; or a hook after a failed append.
int recordedHookRunsOncePerAppendedRow() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "record").ok());
    ScriptedProvider inner;
    DirectAuditPort port(store);
    PersistentAuditProvider audited(inner, port, AuditBinding{"studio_1", "composer_session", "prof"});
    std::vector<std::int64_t> seen;
    audited.setRecordedHook([&](std::int64_t seq, const ai::StructuredRequest&, const ai::StructuredResponse&) { seen.push_back(seq); });
    const auto r = audited.send(plantedRequest());
    CHECK(r.ok && seen.size() == 1 && audited.lastSeq() && seen.front() == *audited.lastSeq());
    CHECK(r.recordedExchange && *r.recordedExchange == seen.front());  // the result says which exchange it came from

    FailingPort failing;
    PersistentAuditProvider broken(inner, failing, AuditBinding{"studio_1", "composer_session", "prof"});
    int calls = 0;
    broken.setRecordedHook([&](std::int64_t, const ai::StructuredRequest&, const ai::StructuredResponse&) { ++calls; });
    const auto r2 = broken.send(plantedRequest());
    CHECK(r2.ok && r2.text == r.text);  // the answer is unchanged
    CHECK(calls == 0 && broken.auditFailures() == 1);
    CHECK(!r2.recordedExchange);  // nothing stored, so no exchange to name
    return 0;
}

// Fault: with transcripts off, text is still written.
int keepExchangeTranscriptFollowsTheSwitch() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "keep").ok());
    const auto a1 = ProviderAuditLog(store).append(row("studio_1"));
    CHECK(a1.ok());
    TestOnlyCipher cipher;
    const auto t = ai::keptTranscript(plantedRequest(), ScriptedProvider().send(plantedRequest()), policyNamingTheAccount());
    const TranscriptText text{t.request, ai::keptAnswerText(t)};
    auto off = keepExchangeTranscript(store, a1.value(), text, cipher);
    CHECK(off.ok() && !off.value());
    CHECK(TranscriptVault(store).list()->empty());
    CHECK(TranscriptVault(store).configure(true, 30).ok());
    auto on = keepExchangeTranscript(store, a1.value(), text, cipher);
    CHECK(on.ok() && on.value());
    auto listed = TranscriptVault(store).list();
    CHECK(listed.ok() && listed->size() == 1);
    const auto& info = listed->front();
    CHECK(info.scheme == "test-only-v1" && info.auditSeq == a1.value());
    CHECK(info.expiresAt.ms == addDays(info.createdAt, 30).ms);
    auto back = TranscriptVault(store).open(info.seq, cipher);
    CHECK(back.ok() && back->request == text.request && back->response == text.response);
    CHECK(holdsNoPlanted(back->request) && holdsNoPlanted(back->response));
    auto again = keepExchangeTranscript(store, a1.value(), text, cipher);  // one transcript per exchange
    CHECK(!again.ok() && again.error().code == "ws.transcript.exists");
    CHECK(TranscriptVault(store).list()->size() == 1);
    return 0;
}

// Fault: today's rule (newest unlinked exchange) links an offline change; here the author carries the exchange only
// when the provider's answer was used.
int authorCarriesItsOwnExchangeOnly() {
    namespace orch = mg::orch;
    orch::Provenance used;
    used.source = orch::ProvenanceSource::Model;
    used.provider = "claude";
    used.exchange = 7;
    const auto a = orch::ProposalAuthor::fromProvenance(used);
    CHECK(a.kind == orch::ProposalAuthorKind::Provider && a.exchange && *a.exchange == 7);
    orch::Provenance offline;  // the offline engines: no exchange, even when one was recorded earlier
    offline.exchange = 7;
    CHECK(!orch::ProposalAuthor::fromProvenance(offline).exchange);
    orch::Provenance fellBack = used;  // a consulted answer that was not used
    fellBack.fallbackReason = "answer is not JSON";
    CHECK(fellBack.source == orch::ProvenanceSource::Model && !orch::ProposalAuthor::fromProvenance(fellBack).exchange);
    CHECK(orch::ProposalAuthor::fromProvenance(fellBack).kind == orch::ProposalAuthorKind::OfflineEngine);
    return 0;
}

// Fault: a port that holds one connection (or opens none per call); a read-only list that can delete.
int openOnUsePortsOpenPerCall() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "ports").ok());
    int opens = 0;
    auto opener = [&]() -> mg::Result<std::shared_ptr<WorkspaceStore>> {
        ++opens;
        return borrowed(store);
    };
    OpenOnUseAuditPort audit(opener);
    const auto firstRow = audit.append(row("studio_1"));
    CHECK(firstRow.ok());
    CHECK(audit.append(row("studio_1")).ok());
    CHECK(opens == 2);
    OpenOnUseTranscriptPort writable(opener);
    CHECK(writable.configure(true, 7).ok());
    TestOnlyCipher cipher;
    CHECK(TranscriptVault(store).save(firstRow.value(), TranscriptText{"q", "a"}, cipher).ok());
    OpenOnUseTranscriptPort readOnly(opener, true);
    CHECK(readOnly.readOnly());
    auto listed = readOnly.list();
    CHECK(listed.ok() && listed->size() == 1);
    CHECK(readOnly.removeAll().error().code == "ws.transcript.read_only");
    CHECK(readOnly.configure(false, 7).error().code == "ws.transcript.read_only");
    CHECK(TranscriptVault(store).list()->size() == 1);
    OpenOnUseTranscriptPort closed(OpenOnUseTranscriptPort::StoreOpener{});
    CHECK(closed.list().error().code == "ws.store.closed");
    return 0;
}

// Fault: only the transcripts go, the records stay (nothing in the window could delete them); or a record's number is given
// again, so a change that still waits is linked to an exchange it did not come from; or music goes with them.
int removingRecordsTakesBothKindsAndNoMusic() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "remove");
    CHECK(svc.ok());
    const auto head = svc->snapshot("main").value().revision;
    const auto versions = svc->history("main", 1000).value().size();
    ProviderAuditLog log(store);
    const auto a1 = log.append(row("studio_1"));
    const auto a2 = log.append(row("studio_1"));
    CHECK(a1.ok() && a2.ok());
    TranscriptVault vault(store);
    CHECK(vault.configure(true, 30).ok());
    TestOnlyCipher cipher;
    CHECK(vault.save(a1.value(), TranscriptText{"q", "a"}, cipher).ok());
    CHECK(vault.exchangeRecords().value() == 2);
    {  // a record is never taken from under its transcript
        auto tx = store.write();
        CHECK(tx.ok());
        CHECK(tx.value()->eraseProviderAudit(utcNow()).error().code == "ws.store.constraint");
    }
    auto opener = [&]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return borrowed(store); };
    OpenOnUseTranscriptPort readOnly(opener, true);
    CHECK(readOnly.exchangeRecords().value() == 2);
    CHECK(readOnly.removeRecords().error().code == "ws.transcript.read_only");
    CHECK(vault.exchangeRecords().value() == 2);

    OpenOnUseTranscriptPort writable(opener);
    auto removed = writable.removeRecords();
    CHECK(removed.ok() && removed.value() == 2);
    CHECK(vault.exchangeRecords().value() == 0 && vault.list()->empty());
    CHECK(vault.settings()->enabled);  // the switch is the person's and stays
    const auto after = svc->snapshot("main").value().revision;
    CHECK(after.id == head.id && after.scoreHash == head.scoreHash);
    CHECK(svc->history("main", 1000).value().size() == versions);
    CHECK(verifyAuditChain(log.entries(100).value()).status == "empty");

    ResultLink late;  // the change of the deleted exchange is approved now
    late.resultHash = head.scoreHash;
    late.revision = head.id;
    const auto a3 = log.append(row("studio_1"));
    CHECK(a3.ok() && a3.value() > a2.value());
    CHECK(log.link(a2.value(), late).error().code == "ws.audit.entry");
    CHECK(!log.entry(a3.value()).value()->resultHash);
    CHECK(verifyAuditChain(log.entries(100).value()).status == "intact");
    auto rd = store.read();
    CHECK(rd.ok());
    const auto builds = auditBuilds(*rd.value());
    CHECK(builds.ok() && builds->damaged == 0 && builds->byRow.size() == 1 && builds->byRow.count(a3.value()) == 1);
    CHECK(verifyAuditChain(log.entries(100).value(), builds.value()).status == "intact");  // MG-4643: no witness of a deleted row
    return 0;
}

}  // namespace

// MG-4704 (FR-006, FR-007): a proposal's author round-trips; a record saved before it loads with no author; a malformed
// author refuses with ws.session.field.
int proposalAuthorKeptAndOldRecordsLoad() {
    SessionRecord r;
    r.origin = "brief";
    SessionProposalRecord p;
    p.id = "p1";
    p.role = "bass_specialist";
    p.status = "staged";
    p.author = SessionAuthor{"offline_engine", "", "", false};
    r.proposals.push_back(p);
    p.id = "p2";
    p.author = SessionAuthor{"provider", "claude", "opus", true};
    r.proposals.push_back(p);
    p.id = "p3";
    p.author.reset();
    r.proposals.push_back(p);
    mg::Json j = sessionRecordToJson(r);
    CHECK(!j["proposals"].asArray()[2].contains("author"));  // written only when known
    auto back = sessionRecordFromJson(mg::Json::parse(j.dump()).value());
    CHECK(back.ok() && back->proposals.size() == 3);
    CHECK(back->proposals[0].author == r.proposals[0].author && back->proposals[1].author == r.proposals[1].author);
    CHECK(!back->proposals[2].author);
    const auto replaced = [&](const std::string& from, const std::string& to) {
        std::string text = j.dump();
        const auto at = text.find(from);
        if (at == std::string::npos) return std::string();
        return text.replace(at, from.size(), to);
    };
    for (const auto& [from, to] : {std::pair<std::string, std::string>{"\"offline_engine\"", "\"robot\""}, {"true", "\"yes\""}}) {
        const std::string text = replaced(from, to);
        CHECK(!text.empty());
        auto refused = sessionRecordFromJson(mg::Json::parse(text).value());
        CHECK(!refused.ok() && refused.error().code == "ws.session.field");
    }
    // Judge 2026-12-26: a model name above 128 bytes is cut when written, at a whole character; the record still loads.
    SessionRecord longName = r;
    std::string model(126, 'm');
    model += "\xC3\xA9\xC3\xA9";  // two 2-byte characters across the limit
    longName.proposals[1].author = SessionAuthor{"provider", std::string(200, 'p'), model, false};
    auto loaded = sessionRecordFromJson(mg::Json::parse(sessionRecordToJson(longName).dump()).value());
    CHECK(loaded.ok() && loaded->proposals.size() == 3 && loaded->proposals[1].author);
    CHECK(loaded->proposals[1].author->model == std::string(126, 'm') + "\xC3\xA9" && loaded->proposals[1].author->provider.size() == 128);
    return 0;
}

MG_TEST_MAIN(mg4207_session_record_check) {
    try {
        if (keptTextIsRedactedAndAnswerHasToolLines()) return 1;
        if (recordedHookRunsOncePerAppendedRow()) return 1;
        if (keepExchangeTranscriptFollowsTheSwitch()) return 1;
        if (authorCarriesItsOwnExchangeOnly()) return 1;
        if (openOnUsePortsOpenPerCall()) return 1;
        if (removingRecordsTakesBothKindsAndNoMusic()) return 1;
        if (proposalAuthorKeptAndOldRecordsLoad()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("mg4207_session_record_check: OK\n");
    return 0;
}
