#pragma once
// Windows DPAPI transcript cipher (MG-491). CryptProtectData / CryptUnprotectData in current-user scope (no
// CRYPTPROTECT_LOCAL_MACHINE), with an application entropy blob and CRYPTPROTECT_UI_FORBIDDEN. Normally only the same
// Windows user, on the same computer, can decrypt; the same entropy must be supplied to decrypt. Every failure is an
// error and never yields plaintext; on other platforms protect/unprotect always fail (no fallback). Output buffers
// are zeroed before they are freed. No network, no files.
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

}  // namespace mg::qt
