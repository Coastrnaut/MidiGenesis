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

private:
    UtcTime now() const;
    WorkspaceStore* store_;
    Clock clock_;
};

// Adds `days` days to a UTC time (exact milliseconds).
UtcTime addDays(UtcTime t, int days);

}  // namespace mg::ws
