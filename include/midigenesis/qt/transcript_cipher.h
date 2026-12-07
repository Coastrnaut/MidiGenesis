#pragma once
// Windows DPAPI transcript cipher (MG-491). CryptProtectData / CryptUnprotectData in current-user scope (no
// CRYPTPROTECT_LOCAL_MACHINE), with an application entropy blob and CRYPTPROTECT_UI_FORBIDDEN. Normally only the same
// Windows user, on the same computer, can decrypt; the same entropy must be supplied to decrypt. Every failure is an
// error and never yields plaintext; on other platforms protect/unprotect always fail (no fallback). Output buffers
// are zeroed before they are freed. No network, no files.
#include <memory>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/transcripts.h"

namespace mg::qt {

class DpapiTranscriptCipher final : public mg::ws::TranscriptCipher {
public:
    // The default entropy is a fixed application label; tests pass another one to model a different protection context.
    explicit DpapiTranscriptCipher(std::string entropy = defaultEntropy());
    static std::string defaultEntropy();
    std::string scheme() const override { return "dpapi-user-v1"; }
    // Errors: transcript.encrypt_failed.
    Result<std::string> protect(std::string_view plaintext) override;
    // Errors: transcript.decrypt_failed (wrong user, wrong entropy, foreign or corrupted blob).
    Result<std::string> unprotect(std::string_view ciphertext) override;

private:
    std::string entropy_;
};

// MG-989: the transcript cipher on platforms without Windows data protection. Protect and unprotect always fail
// (transcript.encrypt_failed / transcript.decrypt_failed) and return no bytes, so nothing is ever stored in plain text.
// A Linux encryption scheme needs a new workspace scheme value and a migration (follow-up).
class UnavailableTranscriptCipher final : public mg::ws::TranscriptCipher {
public:
    std::string scheme() const override { return "unavailable"; }
    Result<std::string> protect(std::string_view plaintext) override;
    Result<std::string> unprotect(std::string_view ciphertext) override;
};

// The platform transcript cipher: DpapiTranscriptCipher (dpapi-user-v1) on Windows, UnavailableTranscriptCipher elsewhere.
std::unique_ptr<mg::ws::TranscriptCipher> makePlatformTranscriptCipher();

}  // namespace mg::qt
