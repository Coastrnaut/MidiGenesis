// MG-2535 part 1 (backlog.r8_262.ac01, backlog.r8_262.ac03; extends MG-490). Qt-free; mock providers and a TEST-ONLY
// cipher only, no network. Spec: specs/2535-mg-2535-extends-mg-490-audit-persistence-privacy-provider-consent-or.
//   ac01: the archive-open report states lost music apart from unavailable transcripts (each reason on its own), always
//         both, "none" when empty, at most 20 sequence numbers; the "no candidate or approval followed" statement; the
//         restore lines and the transcript policy derived from a planted backup manifest; a planted combined statement
//         (the MG-490 behaviour) is caught by the separation check.
//   ac03: an audited exchange links to the actually accepted version (its score hash, the version id, its budget attempt)
//         and no planted prompt text, key or absolute path is stored in a row or appears in the report.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <exception>
#include <string>
#include <vector>

#include "midigenesis/workspace/archive_open_report.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace ai = mg::ai;

const std::string kPlantedText = "PLANTED-PROMPT-c41e write a sad chorus";
// Joined at run time so the repository scan finds no key-shaped literal (the planted value is unchanged).
const std::string kPlantedKey = std::string("sk-ant-api03-") + "PLANTEDKEY0123456789abcdefghijklmnop";
const std::string kPlantedPath = "C:\\Users\\planted-user\\Music\\secret-song.mid";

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

class OtherCipher : public TestOnlyCipher {  // another computer: same scheme, cannot open
public:
    mg::Result<std::string> unprotect(std::string_view) override { return mg::Result<std::string>::fail("transcript.decrypt_failed", "other key"); }
};
// MG-4608: the same scheme, decrypts to bytes without the transcript header: not openable here
class NoHeaderCipher : public TestOnlyCipher {
public:
    mg::Result<std::string> unprotect(std::string_view) override { return std::string("{\"request\":\"x\"}"); }
};

class MockProvider : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:archive-open"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "answer " + kPlantedText + " " + kPlantedKey + " " + kPlantedPath;
        r.providerName = name();
        r.isMock = true;
        r.model = "mock-model";
        r.requestId = "req_archiveopen01";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.inputTokens = 10;
        r.usage.outputTokens = 5;
        r.usage.reported = true;
        return r;
    }
};

ai::StructuredRequest plantedRequest() {
    ai::StructuredRequest r;
    r.model = "mock-model";
    r.system = "system " + kPlantedPath;
    r.turns.push_back(ai::ChatTurn{"user", kPlantedText + " key " + kPlantedKey, {}, {}});
    r.maxTokens = 32;
    return r;
}

std::int64_t audited(WorkspaceStore& store) {
    MockProvider p;
    auto req = plantedRequest();
    auto resp = p.send(req);
    auto s = ProviderAuditLog(store).append(auditEntryFromExchange(AuditBinding{"song", "melody", "prof_test"}, p, req, resp, std::nullopt, utcNow()));
    return s.ok() ? s.value() : -1;
}

mg::Result<ArchiveOpenReport> reportOf(WorkspaceStore& store, ArchiveTranscriptPolicy policy, TranscriptCipher* cipher = nullptr) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    return buildArchiveOpenReport(*rd.value(), policy, cipher);
}

bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }

// The AC-1 separation check: exactly one line says lost music and a different line says unavailable transcripts.
bool separated(const std::vector<std::string>& lines) {
    int music = 0, transcripts = 0;
    for (const auto& l : lines) {
        const bool m = startsWith(l, "music lost: ");
        const bool t = startsWith(l, "transcripts unavailable: ");
        if (m && t) return false;
        music += m ? 1 : 0;
        transcripts += t ? 1 : 0;
    }
    return music == 1 && transcripts == 1;
}

// Planted MG-490 behaviour: one combined statement of what is missing.
std::vector<std::string> plantedCombined(const ArchiveOpenReport& r) {
    return {"missing after opening: " + std::to_string(r.musicLost.size() + r.transcriptsUnavailable()) + " exchange(s)"};
}

int ac01() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "archive-open");
    CHECK(svc.ok());
    auto snap = svc->snapshot("main");
    CHECK(snap.ok());

    // Empty song: both statements, each "none".
    {
        auto r = reportOf(store, ArchiveTranscriptPolicy::Excluded);
        CHECK(r.ok() && r->exchanges == 0);
        auto lines = archiveOpenReportLines(r.value());
        CHECK(lines.size() == 3 && lines[0] == "music lost: none" && lines[1] == "transcripts unavailable: none" &&
              lines[2] == "no candidate or approval followed: none");
    }

    // a1: linked to the accepted version (stored). a2: linked to a result that is then removed (lost music).
    // a3: refused, never linked. a4: has a transcript (test-only cipher).
    const std::int64_t a1 = audited(store), a2 = audited(store), a3 = audited(store), a4 = audited(store);
    CHECK(a1 > 0 && a2 > a1 && a3 > a2 && a4 > a3);
    ProviderAuditLog log(store);
    CHECK(log.link(a1, ResultLink{snap->revision.scoreHash, std::nullopt, snap->revision.id}).ok());
    std::string lostHash;
    {
        auto w = store.write();
        CHECK(w.ok());
        auto put = w.value()->writeBlobs().put(BlobKind::Score, "a result that will not survive");
        CHECK(put.ok());
        lostHash = contentHash(BlobKind::Score, "a result that will not survive");
        CHECK(w.value()->commit().ok());
    }
    CHECK(log.link(a2, ResultLink{lostHash, std::nullopt, std::nullopt}).ok());
    CHECK(log.link(a4, ResultLink{snap->revision.scoreHash, std::nullopt, snap->revision.id}).ok());
    {
        auto w = store.write();
        CHECK(w.ok() && w.value()->deleteBlob(lostHash).ok() && w.value()->commit().ok());
    }
    TranscriptVault vault(store);
    TestOnlyCipher cipher;
    CHECK(vault.configure(true, 30).ok());
    CHECK(vault.save(a4, TranscriptText{"redacted request", "redacted answer"}, cipher).ok());

    // Archive that left transcripts out (the a4 transcript is still in this store: it counts as stored).
    auto ex = reportOf(store, ArchiveTranscriptPolicy::Excluded, &cipher);
    CHECK(ex.ok() && ex->exchanges == 4);
    CHECK(ex->musicLost == std::vector<std::int64_t>{a2});
    CHECK((ex->transcriptsExcluded == std::vector<std::int64_t>{a1, a2, a3}) && ex->transcriptsProtected.empty() &&
          ex->transcriptsNeverRecorded.empty());
    CHECK((ex->noCandidateOrApproval == std::vector<std::int64_t>{a2, a3}) && ex->candidateNoApproval == 0);  // US2
    auto lines = archiveOpenReportLines(ex.value());
    CHECK(lines.size() == 3 && separated(lines));
    CHECK(lines[0] == "music lost: 1 exchange (sequence numbers " + std::to_string(a2) + ")");
    CHECK(lines[1] == "transcripts unavailable: 3 (excluded by the archive: 3)");
    CHECK(lines[2] == "no candidate or approval followed: 2 exchanges (sequence numbers " + std::to_string(a2) + ", " + std::to_string(a3) + ")");
    for (std::int64_t s : {a1, a4}) CHECK(std::find(ex->noCandidateOrApproval.begin(), ex->noCandidateOrApproval.end(), s) == ex->noCandidateOrApproval.end());
    const mg::Json j = archiveOpenReportJson(ex.value());
    CHECK(j["music_lost"]["count"].asInt() == 1 && j["music_lost"]["sequence"].size() == 1);
    CHECK(j["transcripts_unavailable"]["count"].asInt() == 3 && j["transcripts_unavailable"]["excluded_by_archive"].asInt() == 3 &&
          j["transcripts_unavailable"]["protected_not_openable_here"].asInt() == 0 && j["transcripts_unavailable"]["never_recorded"].asInt() == 0);
    CHECK(j["no_candidate_or_approval"]["count"].asInt() == 2 && j["transcript_policy"].asString() == "excluded");

    // Transcripts carried: no cipher (or another computer's) -> protected; without a row -> never recorded.
    OtherCipher other;
    for (TranscriptCipher* c : {static_cast<TranscriptCipher*>(nullptr), static_cast<TranscriptCipher*>(&other)}) {
        auto car = reportOf(store, ArchiveTranscriptPolicy::Carried, c);
        CHECK(car.ok() && car->musicLost == std::vector<std::int64_t>{a2});  // never moved into the transcript statement
        CHECK(car->transcriptsProtected == std::vector<std::int64_t>{a4} && (car->transcriptsNeverRecorded == std::vector<std::int64_t>{a1, a2, a3}));
        auto l = archiveOpenReportLines(car.value());
        CHECK(separated(l) && l[1] == "transcripts unavailable: 4 (protected, cannot be opened here: 1, never recorded: 3)");
    }
    auto readable = reportOf(store, ArchiveTranscriptPolicy::Carried, &cipher);
    CHECK(readable.ok() && readable->transcriptsProtected.empty() && readable->transcriptsUnavailable() == 3);
    // MG-4608 T005: the same scheme that decrypts to bytes without the MGTX1 header, or does not decrypt, counts as protected
    NoHeaderCipher noHeader;
    auto headerless = reportOf(store, ArchiveTranscriptPolicy::Carried, &noHeader);
    CHECK(headerless.ok() && headerless->transcriptsProtected == std::vector<std::int64_t>{a4});
    // MG-4608 T005: a transcript that this cipher opens, but whose stored hash isn't that of its bytes, counts as protected
    {
        auto w = store.write();
        CHECK(w.ok());
        auto info = w.value()->transcriptForAudit(a4);
        CHECK(info.ok() && info.value());
        auto good = w.value()->transcript(info.value()->seq);
        CHECK(good.ok() && good.value());
        ProviderTranscriptRecord changed = *good.value();
        changed.info.auditSeq = a1;
        changed.info.cipherSha256[0] = changed.info.cipherSha256[0] == '0' ? '1' : '0';
        CHECK(w.value()->insertTranscript(changed).ok() && w.value()->commit().ok());
    }
    auto mismatch = reportOf(store, ArchiveTranscriptPolicy::Carried, &cipher);
    CHECK(mismatch.ok() && mismatch->transcriptsProtected == std::vector<std::int64_t>{a1} && (mismatch->transcriptsNeverRecorded == std::vector<std::int64_t>{a2, a3}));

    // Planted MG-490 behaviour: one combined statement fails the separation check.
    CHECK(!separated(plantedCombined(ex.value())));

    // At most 20 sequence numbers per statement, then "and K more"; counts complete.
    for (int i = 0; i < 22; ++i) CHECK(audited(store) > 0);
    auto many = reportOf(store, ArchiveTranscriptPolicy::Excluded);
    CHECK(many.ok() && many->noCandidateOrApproval.size() == 24);
    const auto ml = archiveOpenReportLines(many.value());
    CHECK(ml[2].find("no candidate or approval followed: 24 exchanges (sequence numbers ") == 0 && ml[2].find(", and 4 more)") != std::string::npos);
    CHECK(archiveOpenReportJson(many.value())["no_candidate_or_approval"]["sequence"].size() == kArchiveOpenReportListed);

    // No planted value in any line or in the JSON.
    for (const auto& s : {ml[0], ml[1], ml[2], lines[0], lines[1], lines[2], j.dump(), archiveOpenReportJson(many.value()).dump()})
        CHECK(s.find("PLANTED") == std::string::npos && s.find("sk-ant") == std::string::npos && s.find("Users") == std::string::npos);
    return 0;
}

int cli() {
    // The policy comes from the backup manifest's exclusion list.
    BackupManifest m;
    for (auto t : workspaceExportExclusions()) m.excluded.emplace_back(t);
    m.excluded.emplace_back("local_only_drafts");
    CHECK(archiveTranscriptPolicy(m) == ArchiveTranscriptPolicy::Excluded);
    BackupManifest kept;
    kept.excluded = {"local_only_drafts"};
    CHECK(archiveTranscriptPolicy(kept) == ArchiveTranscriptPolicy::Carried);
    CHECK(archiveTranscriptPolicyName(ArchiveTranscriptPolicy::Excluded) == "excluded");
    // The exact lines the restore command prints after its own two lines.
    ArchiveOpenReport r;
    r.transcriptsExcluded = {1, 2};
    r.transcriptsNeverRecorded = {3};
    r.noCandidateOrApproval = {3};
    const auto lines = archiveOpenReportLines(r);
    CHECK(lines.size() == 3 && lines[0] == "music lost: none" &&
          lines[1] == "transcripts unavailable: 3 (excluded by the archive: 2, never recorded: 1)" &&
          lines[2] == "no candidate or approval followed: 1 exchange (sequence numbers 3)");
    return 0;
}

bool rowHas(const ProviderAuditRecord& e, const std::string& needle) {
    std::string all = e.sessionLabel + e.role + e.providerProfile + e.providerName + e.providerKind + e.model + e.requestId +
                      e.schemaHash + e.requestHash + e.responseHash.value_or("") + e.stopReason + e.failureKind + e.failureCode +
                      e.resultHash.value_or("") + e.chainHash.value_or("") + e.linkHash.value_or("");
    for (const auto& t : e.tools) all += t;
    return all.find(needle) != std::string::npos;
}

int ac03() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "linkage");
    CHECK(svc.ok());
    BudgetLimitValues lim;
    lim.maxRequests = 4;
    CHECK(ProviderBudgetLedger(store).openSession("song", lim).ok());
    DirectBudgetPort budgetPort(store);
    DirectAuditPort auditPort(store);
    MockProvider inner;
    PersistentBudgetProvider budget(inner, budgetPort, BudgetBinding{"song", "melody", "prof_test", ""});
    PersistentAuditProvider audit(budget, auditPort, AuditBinding{"song", "melody", "prof_test"}, [&] { return budget.lastAttempt(); });
    CHECK(audit.send(plantedRequest()).ok && audit.auditFailures() == 0 && audit.lastSeq());
    const std::int64_t seq = *audit.lastSeq();

    // The accepted version: the head of main.
    auto snap = svc->snapshot("main");
    CHECK(snap.ok());
    ProviderAuditLog log(store);
    CHECK(log.link(seq, ResultLink{snap->revision.scoreHash, std::nullopt, snap->revision.id}).ok());

    auto rd = store.read();
    CHECK(rd.ok());
    auto row = rd.value()->providerAudit(seq);
    CHECK(row.ok() && row.value());
    const ProviderAuditRecord& e = *row.value();
    // Linkage read back from the accepted version itself.
    CHECK(e.revision && e.resultHash && e.attempt && budget.lastAttempt() && *e.attempt == *budget.lastAttempt());
    auto accepted = rd.value()->revision(*e.revision);
    CHECK(accepted.ok() && accepted.value() && accepted.value()->scoreHash == *e.resultHash);
    auto bytes = rd.value()->blobs().get(*e.resultHash, BlobKind::Score);
    CHECK(bytes.ok() && contentHash(BlobKind::Score, bytes.value()) == *e.resultHash);
    auto attempt = rd.value()->providerAttempt(*e.attempt);
    CHECK(attempt.ok() && attempt.value());
    CHECK(e.requestHash.size() == 64 && e.responseHash && e.responseHash->size() == 64);
    // Content-free: none of the planted values is stored or reported.
    for (const std::string& planted : {kPlantedText, kPlantedKey, kPlantedPath, std::string("PLANTED"), std::string("secret-song")})
        CHECK(!rowHas(e, planted));
    auto rep = buildArchiveOpenReport(*rd.value(), ArchiveTranscriptPolicy::Excluded);
    CHECK(rep.ok() && rep->musicLost.empty() && rep->noCandidateOrApproval.empty());
    std::string all = archiveOpenReportJson(rep.value()).dump();
    for (const auto& l : archiveOpenReportLines(rep.value())) all += l;
    CHECK(all.find("PLANTED") == std::string::npos && all.find("sk-ant") == std::string::npos && all.find("\\Users") == std::string::npos &&
          all.find(*e.resultHash) == std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(archive_open_report_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    try {
        if (part == "ac01") {
            if (ac01() || cli()) return 1;
        } else if (part == "ac03") {
            if (ac03()) return 1;
        } else {
            std::fprintf(stderr, "usage: archive_open_report_check ac01|ac03\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("archive_open_report_check: OK\n");
    return 0;
}
