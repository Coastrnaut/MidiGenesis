#pragma once
// Claude API key file and accounts (MG-169/MG-172 amendment, owner decision 2026-11-30). Pure C++20 in the
// composition core (no Qt, no network, no file I/O): the parser for an owner-managed, git-ignored plain-text key
// file listing one account per block (e-mail line, key line), the key-source precedence, a thread-safe account pool
// and the account failover decorator. Failover policy, exactly: a key the provider reports as unusable (401
// authentication, 403 permission) moves automatically to the next account in file order with a visible notice
// naming both e-mails; usage, rate and spend limits (429 incl. ramp limits, spend limits, 529 overloaded) never
// switch accounts automatically: the call stops and a notice names the account, the limit and the retry time.
// Key text is never part of an issue, notice, label, summary or log line; masked() is the only display form.
#include <cstddef>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

// MG-4060: the shape check of a Claude key, the same as validateClaudeKey (claude_connect.h): trimmed, 20..512
// printable ASCII characters without spaces, no key of another provider, no web address. Other unfamiliar prefixes are
// accepted. Codes cred.*; messages never contain the key.
inline constexpr std::size_t kMinApiKeyChars = 20;
inline constexpr std::size_t kMaxApiKeyChars = 512;
Result<std::string> validateApiKeyShape(std::string_view key);

// Plain address check (no network): one '@', non-empty local part, a dot in the domain, printable ASCII without
// spaces, commas or quotes, at most 254 characters.
bool looksLikeEmail(std::string_view text);

// "sk-ant-…WXYZ" for keys with the Anthropic prefix, "…WXYZ" otherwise (the last four characters only).
std::string maskApiKey(std::string_view key);

inline constexpr std::size_t kMaxKeyFileBytes = 64 * 1024;
inline constexpr std::size_t kMaxKeyFileAccounts = 64;

struct KeyAccount {
    std::string email;  // as written (trimmed); compared case-insensitively
    std::string key;    // validated key text; never printed
    int emailLine = 0;  // 1-based line numbers in the file
    int keyLine = 0;    // == emailLine for the one-line form
    std::string masked() const { return maskApiKey(key); }
};

struct KeyFileIssue {
    int line = 0;          // 1-based; 0 = the whole file
    std::string code;      // keyfile.too_large, keyfile.missing_key, keyfile.key_without_email, keyfile.invalid_key,
                           // keyfile.duplicate_email, keyfile.duplicate_key, keyfile.too_many_accounts
    std::string message;   // never contains key text
};

struct KeyFileParse {
    std::vector<KeyAccount> accounts;  // file order
    std::vector<KeyFileIssue> issues;
};

// UTF-8, CRLF or LF, optional BOM. Blocks separated by blank lines; a block is an e-mail line followed by a key
// line; "email key" and "email,key" on one line are accepted too. Surrounding whitespace, trailing blank lines and
// '#' comment lines are ignored. Malformed blocks are reported by line number and skipped; duplicates keep the first.
KeyFileParse parseKeyFile(std::string_view text);
// "line 3: keyfile.invalid_key: ..." lines joined by '\n' (no key text).
std::string describeIssues(const std::vector<KeyFileIssue>& issues);

// Adds or replaces one account in the file text, preserving every other line (comments included): an existing
// e-mail (case-insensitive) gets its key line replaced in place (the one-line form is rewritten as "email key"),
// otherwise a new block is appended after a blank line. The key is validated first (codes as validateApiKeyShape,
// keyfile.bad_email). Line endings follow the existing text (CRLF if it has any), LF for a new file.
Result<std::string> upsertKeyFileAccount(std::string_view text, std::string_view email, std::string_view key);

// Overwrites the characters of a string before releasing it (best effort; the optimiser may not elide it).
void wipeString(std::string& s);

// MG-4337: who pays for a request: the name under which the window shows the account, and the key that goes with it. Kept for one
// send only; the key is overwritten when the object goes.
struct PayingAccount {
    std::string name;
    std::string key;
    ~PayingAccount() { wipeString(key); }
    bool operator==(const PayingAccount&) const = default;
};

// MG-4337: "salt:sum" over name and key, by which the same account and key is recognised later. The key hides the name in the sum, and a new
// salt each time keeps two songs from showing that the same account pays for them.
std::string accountMark(const PayingAccount& a);
// MG-5429: the paying account as a page names it. No key; an empty mark: it can't be determined.
struct ShownAccount {
    std::string name, mark;
};
ShownAccount shownAccount(const PayingAccount& a);
// An account that can't be determined, then or now, is never the same.
bool sameAccount(const std::string& mark, const PayingAccount& now);

// ---------------- key source precedence ----------------
inline constexpr const char* kCredentialManagerAccount = "credential-manager";  // persisted selection token
enum class KeySource { None, ExplicitSelection, KeyFileFirst, CredentialManager, KeyRing };
std::string keySourceName(KeySource s);  // none | explicit-selection | key-file-first | credential-manager | key-ring

struct KeySelection {
    KeySource source = KeySource::None;
    int index = -1;     // key-file account index, -1 when the Credential Manager key (or nothing) is used
    std::string email;  // empty for the Credential Manager key
    std::string note;   // why a stored selection was not honoured (e-mail only, never key text)
};
// Precedence: explicit selection (a key-file e-mail or kCredentialManagerAccount) > the first key-file account > the
// Credential Manager key. A selection that no longer matches falls through with a note.
KeySelection resolveKeySelection(const std::vector<KeyAccount>& accounts, std::string_view explicitSelection, bool credentialManagerHasKey);

// MG-1329: where the key of a connect comes from when a key-ring label is chosen. An empty label: the precedence above
// (oldRoute). A label: only the key ring under that label, never the key file, the Credential Manager key or another
// label; refusal then holds connect.ring_label_invalid (its length is named, never its text) or connect.ring_key_missing.
struct ConnectKeyPlan {
    bool oldRoute = true;
    KeySource source = KeySource::None;  // KeyRing, or None: the old precedence decides, or refused
    Status refusal = okStatus();
};
ConnectKeyPlan connectKeyPlan(std::string_view ringLabel, bool ringHasKey);

// ---------------- account pool ----------------
// Thread-safe (the provider job runs on a worker thread while the GUI reads it). Holds the key-file accounts for the
// session only; keys are wiped when replaced or cleared.
class AccountPool {
public:
    AccountPool() = default;
    ~AccountPool();
    AccountPool(const AccountPool&) = delete;
    AccountPool& operator=(const AccountPool&) = delete;

    void setAccounts(std::vector<KeyAccount> accounts);  // active = none; usable marks reset
    void clear();
    int size() const;
    std::vector<std::string> emails() const;
    std::vector<std::string> maskedKeys() const;
    // Selects a key-file account; -1 = none (the Credential Manager key is used). Clears its "unusable" mark.
    bool selectIndex(int index);
    bool selectEmail(std::string_view email);  // case-insensitive
    int activeIndex() const;
    std::string activeEmail() const;           // empty when no key-file account is active
    std::optional<std::string> activeKey() const;
    std::optional<std::string> keyFor(std::string_view email) const;  // MG-4316: of a named account; the choice stays
    std::optional<PayingAccount> activeAccount() const;  // MG-4337: name and key of the same moment
    std::string nameOf(const std::string& mark) const;   // MG-5429: the account with this accountMark(); empty: none of these
    bool isUnusable(int index) const;
    // Marks the active account unusable for this session and activates the next usable one in file order
    // (wrapping around). Returns the new index, or nullopt when no usable account is left (active becomes none).
    std::optional<int> failoverFromActive();
    // True after failoverFromActive found no usable account; cleared by any selection or setAccounts. While true the
    // studio sends nothing rather than falling back to another key source silently.
    bool exhausted() const;

private:
    mutable std::mutex m_;
    std::vector<KeyAccount> accounts_;
    std::vector<bool> unusable_;
    int active_ = -1;
    bool exhausted_ = false;
};

// ---------------- failover ----------------
enum class AccountNoticeKind { Switched, Exhausted, LimitReached };
struct AccountNotice {
    AccountNoticeKind kind = AccountNoticeKind::Switched;
    std::string fromEmail;
    std::string toEmail;      // Switched only
    FailureKind failure = FailureKind::None;
    int httpStatus = 0;
    int retryAfterMs = -1;    // LimitReached: as given by the provider, -1 when none
    std::string text;         // shown to the user; e-mails, kinds and times only, never keys
};
bool isUnusableKeyFailure(FailureKind k);  // authentication, permission
bool isUsageLimitFailure(FailureKind k);   // rate_limited, spend_limit, overloaded

// Decorator applying the failover policy around an adapter whose credential source reads pool.activeKey() on every
// send. It only acts while a key-file account is active; with the Credential Manager key it passes through.
class AccountFailoverProvider : public ModelProvider {
public:
    using NoticeSink = std::function<void(const AccountNotice&)>;
    AccountFailoverProvider(ModelProvider& inner, AccountPool& pool, NoticeSink sink = {}) : inner_(inner), pool_(pool), sink_(std::move(sink)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;  // never throws
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    const std::vector<AccountNotice>& notices() const { return notices_; }

private:
    ModelProvider& inner_;
    AccountPool& pool_;
    NoticeSink sink_;
    std::vector<AccountNotice> notices_;
    void emitNotice(AccountNotice n);
};

}  // namespace mg::ai
