// Qt-free transcript vault check (MG-491): links only mg_core, runs in every preset including core-only.
// Uses a TEST-ONLY cipher (byte rotation plus a tag; scheme "test-only-v1"). It is not encryption and proves only the
// vault's rules: default off, re-redaction refusal, size bounds, one transcript per audit row, the cipher is called
// before anything is stored and a failing cipher stores nothing (no plaintext path), integrity and format checks,
// expiry and purge, delete that leaves audit rows intact, and a listing that never calls the cipher. Real protection
// (Windows DPAPI) is tested in tests/qt/test_transcript_dpapi.cpp.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>

#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace/writer_queue.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace ai = mg::ai;

const std::string kMarker = "TRANSCRIPT-MARKER-41aa";

class TestOnlyCipher : public TranscriptCipher {
public:
    std::string scheme() const override { return "test-only-v1"; }
    mg::Result<std::string> protect(std::string_view p) override {
        ++protects;
        if (fail) return mg::Result<std::string>::fail("transcript.encrypt_failed", "test cipher refuses");
        std::string out = "TEST";
        for (char c : p) out.push_back(static_cast<char>(static_cast<unsigned char>(c) ^ 0x5a));
        return out;
    }
    mg::Result<std::string> unprotect(std::string_view c) override {
        ++unprotects;
        if (c.substr(0, 4) != "TEST") return mg::Result<std::string>::fail("transcript.decrypt_failed", "not a test blob");
        std::string out;
        for (char ch : c.substr(4)) out.push_back(static_cast<char>(static_cast<unsigned char>(ch) ^ 0x5a));
        return out;
    }
    int protects = 0, unprotects = 0;
    bool fail = false;
};

std::int64_t addAudit(WorkspaceStore& store) {
    ProviderAuditRecord e;
    e.sessionLabel = "song";
    e.role = "melody";
    e.providerProfile = "prof";
    e.providerName = "mock";
    e.providerKind = "offline";
    e.model = "m";
    e.schemaHash = e.requestHash = std::string(64, 'a');
    e.responseHash = std::string(64, 'b');
    e.outcome = AuditOutcome::Completed;
    e.createdAt = utcNow();
    auto s = ProviderAuditLog(store).append(e);
    return s.ok() ? s.value() : -1;
}

int run() {
    MemoryWorkspaceStore store;
    CHECK(WorkspaceService::create(store, "transcripts").ok());
    UtcTime clockNow{1'800'000'000'000};
    TranscriptVault vault(store, [&] { return clockNow; });
    TestOnlyCipher cipher;
    const std::int64_t a1 = addAudit(store), a2 = addAudit(store), a3 = addAudit(store);
    CHECK(a1 > 0 && a2 > 0 && a3 > 0);
    const TranscriptText text{"compose " + kMarker, "answer " + kMarker};

    // US1: off by default; nothing stored, the cipher is not even called.
    auto s0 = vault.settings();
    CHECK(s0.ok() && !s0->enabled && s0->retentionDays == 0);
    CHECK(vault.save(a1, text, cipher).error().code == "ws.transcript.disabled");
    CHECK(cipher.protects == 0 && vault.list()->empty());
    CHECK(vault.configure(true, 0).error().code == "ws.transcript.retention");
    CHECK(vault.configure(true, 366).error().code == "ws.transcript.retention");
    CHECK(vault.configure(true, 30).ok());
    CHECK(vault.settings()->enabled && vault.settings()->retentionDays == 30);

    // Refusals: unredacted secret, too large, unknown audit row; a failing cipher stores nothing.
    CHECK(vault.save(a1, TranscriptText{"key sk-ant-api03-fake-0123456789abcdefghijklmnop", "x"}, cipher).error().code ==
          "ws.transcript.unredacted");
    CHECK(vault.save(a1, TranscriptText{std::string(kMaxTranscriptPlaintext, 'x'), ""}, cipher).error().code == "ws.transcript.too_large");
    CHECK(vault.save(9999, text, cipher).error().code == "ws.transcript.audit");
    cipher.fail = true;
    CHECK(vault.save(a1, text, cipher).error().code == "ws.transcript.encrypt");
    cipher.fail = false;
    CHECK(vault.list()->empty());

    // US2: stored as ciphertext only; opens back exactly; one per audit row.
    auto t1 = vault.save(a1, text, cipher);
    CHECK(t1.ok());
    CHECK(vault.save(a1, text, cipher).error().code == "ws.transcript.exists");
    {
        auto rd = store.read();
        auto rec = rd.value()->transcript(t1.value());
        CHECK(rec.ok() && rec.value());
        CHECK(rec.value()->ciphertext.find(kMarker) == std::string::npos);
        CHECK(rec.value()->info.scheme == "test-only-v1" && rec.value()->info.plaintextBytes > 0);
    }
    auto back = vault.open(t1.value(), cipher);
    CHECK(back.ok() && back->request == text.request && back->response == text.response);
    // A cipher of another scheme is refused before decrypting.
    class OtherScheme : public TestOnlyCipher {
        std::string scheme() const override { return "dpapi-user-v1"; }
    } other;
    CHECK(vault.open(t1.value(), other).error().code == "ws.transcript.scheme");
    CHECK(vault.open(12345, cipher).error().code == "ws.transcript.missing");

    // Listing never decrypts.
    const int before = cipher.unprotects;
    auto infos = vault.list();
    CHECK(infos.ok() && infos->size() == 1 && cipher.unprotects == before);
    CHECK(infos->front().expiresAt.ms == clockNow.ms + 30LL * 86'400'000);

    // US3: expiry and purge; changing the retention does not re-date stored transcripts.
    CHECK(vault.configure(true, 1).ok());
    clockNow.ms += 2LL * 86'400'000;
    auto t2 = vault.save(a2, text, cipher);  // expires one day after now
    CHECK(t2.ok());
    auto purged = vault.purgeExpired(UtcTime{clockNow.ms + 86'400'000 - 1});
    CHECK(purged.ok() && purged.value() == 0);
    purged = vault.purgeExpired(UtcTime{clockNow.ms + 86'400'000});
    CHECK(purged.ok() && purged.value() == 1);
    CHECK(vault.list()->size() == 1 && vault.list()->front().seq == t1.value());
    purged = vault.purgeExpired(UtcTime{clockNow.ms + 40LL * 86'400'000});
    CHECK(purged.ok() && purged.value() == 1 && vault.list()->empty());

    // Delete one / all; audit rows stay; turning off does not delete but stops new saves.
    auto t3 = vault.save(a3, text, cipher);
    CHECK(t3.ok());
    CHECK(vault.configure(false, 1).ok());
    CHECK(vault.list()->size() == 1);
    CHECK(vault.save(a1, text, cipher).error().code == "ws.transcript.disabled");
    CHECK(vault.remove(t3.value()).ok());
    CHECK(vault.remove(t3.value()).error().code == "ws.transcript.missing");
    CHECK(vault.configure(true, 5).ok());
    CHECK(vault.save(a1, text, cipher).ok() && vault.save(a2, text, cipher).ok());
    auto all = vault.removeAll();
    CHECK(all.ok() && all.value() == 2 && vault.list()->empty());
    auto audits = ProviderAuditLog(store).entries(10);
    CHECK(audits.ok() && audits->size() == 3);
    return 0;
}

// MG-492: the ports offer settings, metadata and deletion only, directly or through the writer queue; the export
// exclusion rule names the transcript tables.
int runPorts() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    CHECK(WorkspaceService::create(*mem, "ports").ok());
    const std::int64_t a1 = addAudit(*mem), a2 = addAudit(*mem);
    TestOnlyCipher cipher;
    {
        DirectTranscriptPort direct(*mem);
        CHECK(!direct.settings()->enabled);
        CHECK(direct.configure(true, 9).ok());
        TranscriptVault vault(*mem);
        CHECK(vault.save(a1, TranscriptText{"q", "a"}, cipher).ok() && vault.save(a2, TranscriptText{"q", "a"}, cipher).ok());
        CHECK(direct.list()->size() == 2);
    }
    auto q = WriterQueue::start([mem]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(mem); });
    CHECK(q.ok());
    QueuedTranscriptPort queued(*q.value());
    CHECK(queued.settings()->retentionDays == 9);
    auto rows = queued.list();
    CHECK(rows.ok() && rows->size() == 2);
    CHECK(queued.remove(rows->front().seq).ok());
    CHECK(queued.remove(rows->front().seq).error().code == "ws.transcript.missing");
    CHECK(queued.purgeExpired(UtcTime{0}).value() == 0);
    CHECK(queued.removeAll().value() == 1);
    CHECK(queued.configure(false, 9).ok() && !queued.settings()->enabled);
    q.value()->stop();
    CHECK(cipher.unprotects == 0);
    CHECK(ProviderAuditLog(*mem).entries(10)->size() == 2);
    const auto& excluded = workspaceExportExclusions();
    CHECK(excluded.size() == 2 && excluded[0] == "provider_transcripts" && excluded[1] == "transcript_settings");
    CHECK(!exportExclusionReason().empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN(transcript_vault_core_check) {
    try {
        if (run()) return 1;
        if (runPorts()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("transcript_vault_check: OK\n");
    return 0;
}
