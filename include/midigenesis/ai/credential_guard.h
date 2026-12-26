#pragma once
// MG-4741: a test run never reads, overwrites or deletes the person's stored keys
// (specs/4741-mg-4741-credential-store-test-guard/contracts/credential-guard.md). With MG_NO_LIVE_CALLS=1 every platform
// credential store asks this rule before it calls the operating system:
//   - a test target starts with "MidiGenesis/test/" (byte for byte) and is longer than that. No target of the studio does;
//   - any other target is refused: a read answers "nothing stored", a write or delete fails with cred.live_refused.
// Without the variable nothing changes.
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr std::string_view kTestCredentialPrefix = "MidiGenesis/test/";
inline constexpr const char* kCredentialRefusedCode = "cred.live_refused";

bool isTestCredentialTarget(std::string_view target);

// The refusal for `target`, or nullopt when the store may go on. The message holds neither the target nor a key.
std::optional<Error> credentialRefusal(std::string_view target);

// The same question for the record of the key ring whose credentials are named `targetPrefix` + label (labels, caps, spend,
// terms): false when a test run must not get the person's record as its default.
bool defaultKeyRingRecordAllowed(std::string_view targetPrefix);

// The key-ring store `inner`, whose credentials are named `targetPrefix` + label, behind the rule. Labels and keys are
// checked first, so a malformed one keeps its own code.
std::shared_ptr<KeyVault> guardedKeyVault(std::shared_ptr<KeyVault> inner, std::string targetPrefix);

}  // namespace mg::ai
