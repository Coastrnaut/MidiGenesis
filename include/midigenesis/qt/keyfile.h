#pragma once
// Claude API key file (MG-169/MG-172 amendment, owner decision 2026-11-30). File access for the owner-managed,
// git-ignored plain-text key file parsed by mg::ai::parseKeyFile, and the credential source that applies the key
// precedence (explicit GUI selection > first key-file account > Credential Manager key). The key file is an
// explicit, opt-in key source: it is only read when the user set its path. Keys from it are never written to
// settings, projects, exports, logs, audit records or transcripts; every loaded key is registered for redaction.
#include <QString>
#include <memory>

#include "midigenesis/ai/keyfile.h"
#include "midigenesis/core/result.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/credentials.h"

namespace mg::qt {

inline constexpr const char* kKeyFileDefaultName = "claude-api.txt";  // git-ignored in the repository

// Reads and parses the file (at most mg::ai::kMaxKeyFileBytes). Codes: keyfile.path_empty, keyfile.not_found,
// keyfile.unreadable, keyfile.too_large. Malformed blocks are reported in the parse issues (line numbers only).
Result<mg::ai::KeyFileParse> loadKeyFile(const QString& path);

// Adds or replaces one account (mg::ai::upsertKeyFileAccount) and writes the file atomically (QSaveFile), creating
// it when missing. Error messages never contain the key. MG-4916: windows take turns for the whole read and write; code
// keyfile.busy when another program holds the file for 2 seconds, and then the file is unchanged.
Result<bool> saveKeyFileAccount(const QString& path, const QString& email, const QString& key);

// Credential source for the Claude adapter: the active key-file account of `pool` when there is one, otherwise the
// MG-169 store (makeCredentialSource). Read lazily on every request, so an account switch applies to the next send.
CredentialSource makeAccountCredentialSource(std::shared_ptr<mg::ai::AccountPool> pool, std::shared_ptr<CredentialStore> store,
                                             CredentialPolicy policy);

}  // namespace mg::qt
