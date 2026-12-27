#pragma once
// Optional encrypted transcripts (MG-491). Contract: specs/491-mg-491-optional-encrypted-transcripts/contracts/transcripts.md.
// The workspace keeps provider conversation text only when the musician switched transcripts on (default off), only
// as already-redacted text (re-checked: redacting it again must change nothing), only for an existing MG-490 audit
// row, and only as ciphertext produced by a TranscriptCipher before anything is written. If the cipher fails or is
// absent nothing is stored: there is no plaintext path. Each transcript has an expiry fixed at save time; expired ones
// are purged on request; any or all can be deleted (ciphertext zeroed, row removed) without touching audit rows,
// attempts or music. Listing returns metadata and never decrypts. Part of mg_core: no Qt, no network, no cipher of its
// own (the Windows DPAPI cipher lives in mg_qtsupport, include/midigenesis/qt/transcript_cipher.h).
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::size_t kMaxTranscriptPlaintext = 1024 * 1024;
inline constexpr std::size_t kMaxTranscriptCiphertext = 2 * 1024 * 1024;
inline constexpr std::string_view kTranscriptMagic = "MGTX1\n";

class TranscriptCipher {
public:
    virtual ~TranscriptCipher() = default;
    virtual std::string scheme() const = 0;  // "dpapi-user-v1" (or "test-only-v1" in core tests)
    virtual Result<std::string> protect(std::string_view plaintext) = 0;
    virtual Result<std::string> unprotect(std::string_view ciphertext) = 0;
};

struct TranscriptText {
    std::string request;   // redacted
    std::string response;  // redacted
};

struct TranscriptSettings {
    bool enabled = false;
    int retentionDays = 0;  // 1..365 when configured
};

class TranscriptVault {
public:
    using Clock = std::function<UtcTime()>;
    explicit TranscriptVault(WorkspaceStore& store, Clock clock = {});

    Result<TranscriptSettings> settings();
    // Errors: ws.transcript.retention (1..365), ws.store.*. Does not delete or re-date existing transcripts.
    Status configure(bool enabled, int retentionDays);
    // Errors: ws.transcript.disabled, ws.transcript.unredacted, ws.transcript.too_large, ws.transcript.audit,
    // ws.transcript.exists, ws.transcript.encrypt, ws.store.*.
    Result<std::int64_t> save(std::int64_t auditSeq, const TranscriptText& text, TranscriptCipher& cipher);
    // Errors: ws.transcript.missing, ws.transcript.scheme, ws.transcript.integrity, ws.transcript.decrypt,
    // ws.transcript.format.
    Result<TranscriptText> open(std::int64_t seq, TranscriptCipher& cipher);
    Result<std::vector<TranscriptInfo>> list();  // metadata only
    Status remove(std::int64_t seq);             // ws.transcript.missing
    Result<int> removeAll();
    Result<int> purgeExpired(UtcTime now);       // expires_at <= now
    // MG-4207: the records of AI exchanges without text (audit rows): how many there are, and the deletion of all of them
    // together with every transcript. Returns the number of records deleted. Music, versions, history, candidates and the
    // spend record stay; the link between an accepted score and its exchange goes with the record.
    Result<std::size_t> exchangeRecords();
    Result<int> removeRecords();

private:
    UtcTime now() const;
    WorkspaceStore* store_;
    Clock clock_;
};

// ---------------- MG-492 transcript controls ----------------

// What an interface may do with transcripts: settings, metadata and deletion. There is deliberately no way to
// decrypt through this port.
class TranscriptPort {
public:
    virtual ~TranscriptPort() = default;
    virtual Result<TranscriptSettings> settings() = 0;
    virtual Status configure(bool enabled, int retentionDays) = 0;
    virtual Result<std::vector<TranscriptInfo>> list() = 0;
    virtual Status remove(std::int64_t seq) = 0;
    virtual Result<int> removeAll() = 0;
    virtual Result<int> purgeExpired(UtcTime now) = 0;
    // MG-4207 (see TranscriptVault). Ports without these records report none and refuse the deletion.
    virtual Result<std::size_t> exchangeRecords() { return std::size_t{0}; }
    virtual Result<int> removeRecords() {
        return Result<int>::fail("ws.store.not_supported", "the records of AI exchanges cannot be deleted here");
    }
};

// Runs on the caller's thread over a caller-owned store (tests, single-threaded hosts).
class DirectTranscriptPort final : public TranscriptPort {
public:
    explicit DirectTranscriptPort(WorkspaceStore& store) : vault_(store) {}
    Result<TranscriptSettings> settings() override { return vault_.settings(); }
    Status configure(bool enabled, int days) override { return vault_.configure(enabled, days); }
    Result<std::vector<TranscriptInfo>> list() override { return vault_.list(); }
    Status remove(std::int64_t seq) override { return vault_.remove(seq); }
    Result<int> removeAll() override { return vault_.removeAll(); }
    Result<int> purgeExpired(UtcTime now) override { return vault_.purgeExpired(now); }
    Result<std::size_t> exchangeRecords() override { return vault_.exchangeRecords(); }
    Result<int> removeRecords() override { return vault_.removeRecords(); }

private:
    TranscriptVault vault_;
};

class WriterQueue;
// Runs every call as a job of the workspace writer queue (the studio path) and waits for it. Not callable from a job.
class QueuedTranscriptPort final : public TranscriptPort {
public:
    explicit QueuedTranscriptPort(WriterQueue& queue) : queue_(queue) {}
    Result<TranscriptSettings> settings() override;
    Status configure(bool enabled, int retentionDays) override;
    Result<std::vector<TranscriptInfo>> list() override;
    Status remove(std::int64_t seq) override;
    Result<int> removeAll() override;
    Result<int> purgeExpired(UtcTime now) override;
    Result<std::size_t> exchangeRecords() override;
    Result<int> removeRecords() override;

private:
    WriterQueue& queue_;
};

// MG-4207: keeps the transcript of audit row `auditSeq` when the song's transcripts are on. ok(false): off, nothing
// written; ok(true): kept. Errors as TranscriptVault::save (ws.transcript.*), ws.store.*.
Result<bool> keepExchangeTranscript(WorkspaceStore& store, std::int64_t auditSeq, const TranscriptText& text, TranscriptCipher& cipher);

// MG-4207: opens the song store for each call (one connection per call; safe beside the document's own connection).
// Read-only: settings and list work; configure, remove, removeAll, purgeExpired and removeRecords fail with ws.transcript.read_only.
class OpenOnUseTranscriptPort final : public TranscriptPort {
public:
    using StoreOpener = std::function<Result<std::shared_ptr<WorkspaceStore>>()>;
    explicit OpenOnUseTranscriptPort(StoreOpener open, bool readOnly = false) : open_(std::move(open)), readOnly_(readOnly) {}
    bool readOnly() const { return readOnly_; }
    Result<TranscriptSettings> settings() override;
    Status configure(bool enabled, int retentionDays) override;
    Result<std::vector<TranscriptInfo>> list() override;
    Status remove(std::int64_t seq) override;
    Result<int> removeAll() override;
    Result<int> purgeExpired(UtcTime now) override;
    Result<std::size_t> exchangeRecords() override;
    Result<int> removeRecords() override;

private:
    template <class T, class F>
    Result<T> withVault(bool change, F&& f);
    std::mutex m_;
    StoreOpener open_;
    bool readOnly_;
};

// Tables a project export (MG-353 archive) must never include: transcripts and their settings.
const std::vector<std::string_view>& workspaceExportExclusions();
std::string_view exportExclusionReason();

// Adds `days` days to a UTC time (exact milliseconds).
UtcTime addDays(UtcTime t, int days);

}  // namespace mg::ws
