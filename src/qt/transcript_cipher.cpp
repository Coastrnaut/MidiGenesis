// MG-491 Windows DPAPI transcript cipher. See include/midigenesis/qt/transcript_cipher.h.
#include "midigenesis/qt/transcript_cipher.h"
#include "midigenesis/workspace/platform_transcript_cipher.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dpapi.h>
#endif

namespace mg::qt {

DpapiTranscriptCipher::DpapiTranscriptCipher(std::string entropy) : entropy_(std::move(entropy)) {}

std::string DpapiTranscriptCipher::defaultEntropy() { return "MidiGenesis workspace transcript v1"; }

#ifdef _WIN32
namespace {
DATA_BLOB blobOf(std::string_view s) {
    return DATA_BLOB{static_cast<DWORD>(s.size()), reinterpret_cast<BYTE*>(const_cast<char*>(s.data()))};
}
std::string takeAndFree(DATA_BLOB& out) {
    std::string s(reinterpret_cast<const char*>(out.pbData), static_cast<std::size_t>(out.cbData));
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    return s;
}
}  // namespace

Result<std::string> DpapiTranscriptCipher::protect(std::string_view plaintext) {
    if (plaintext.size() > 0x7fffffffu) return Result<std::string>::fail("transcript.encrypt_failed", "transcript too large");
    DATA_BLOB in = blobOf(plaintext);
    DATA_BLOB entropy = blobOf(entropy_);
    DATA_BLOB out{};
    if (!CryptProtectData(&in, L"MidiGenesis transcript", &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out))
        return Result<std::string>::fail("transcript.encrypt_failed",
                                         "Windows data protection refused to encrypt (error " + std::to_string(GetLastError()) + "); nothing was saved");
    return takeAndFree(out);
}

Result<std::string> DpapiTranscriptCipher::unprotect(std::string_view ciphertext) {
    if (ciphertext.empty() || ciphertext.size() > 0x7fffffffu)
        return Result<std::string>::fail("transcript.decrypt_failed", "not a protected transcript");
    DATA_BLOB in = blobOf(ciphertext);
    DATA_BLOB entropy = blobOf(entropy_);
    DATA_BLOB out{};
    if (!CryptUnprotectData(&in, nullptr, &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out))
        return Result<std::string>::fail("transcript.decrypt_failed",
                                         "this transcript cannot be decrypted by this Windows user on this computer (error " +
                                             std::to_string(GetLastError()) + ")");
    return takeAndFree(out);
}
#else
Result<std::string> DpapiTranscriptCipher::protect(std::string_view) {
    return Result<std::string>::fail("transcript.encrypt_failed", "Windows data protection is not available; nothing was saved");
}
Result<std::string> DpapiTranscriptCipher::unprotect(std::string_view) {
    return Result<std::string>::fail("transcript.decrypt_failed", "Windows data protection is not available");
}
#endif

// MG-989: no Windows data protection on this platform; never yields or stores plaintext.
Result<std::string> UnavailableTranscriptCipher::protect(std::string_view) {
    return Result<std::string>::fail("transcript.encrypt_failed",
                                     "encrypted transcripts need Windows data protection, which this platform does not have; nothing was saved");
}
Result<std::string> UnavailableTranscriptCipher::unprotect(std::string_view) {
    return Result<std::string>::fail("transcript.decrypt_failed",
                                     "encrypted transcripts need Windows data protection, which this platform does not have");
}

std::unique_ptr<mg::ws::TranscriptCipher> makePlatformTranscriptCipher() {
#ifdef _WIN32
    return std::make_unique<DpapiTranscriptCipher>();
#else
    return std::make_unique<UnavailableTranscriptCipher>();
#endif
}

}  // namespace mg::qt

// The non-Qt seam of include/midigenesis/workspace/platform_transcript_cipher.h (the workspace command line's way in).
std::unique_ptr<mg::ws::TranscriptCipher> mg::ws::makePlatformTranscriptCipher() { return mg::qt::makePlatformTranscriptCipher(); }
