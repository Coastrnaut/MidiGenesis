// Claude API key file and accounts (MG-169/MG-172 amendment): parser, precedence, account pool and the failover
// decorator. Core module: no Qt, no network, no file I/O. Key text never enters an issue, notice or summary.
#include "midigenesis/ai/keyfile.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <random>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {
constexpr const char* kEllipsis = "\xE2\x80\xA6";  // U+2026

std::string_view trim(std::string_view s) {
    auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f'; };
    while (!s.empty() && ws(s.front())) s.remove_prefix(1);
    while (!s.empty() && ws(s.back())) s.remove_suffix(1);
    return s;
}

std::string lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

bool sameEmail(std::string_view a, std::string_view b) { return lower(a) == lower(b); }

std::string_view stripBom(std::string_view s) {
    if (s.size() >= 3 && static_cast<unsigned char>(s[0]) == 0xEF && static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF)
        s.remove_prefix(3);
    return s;
}

std::vector<std::string_view> splitLines(std::string_view s) {
    std::vector<std::string_view> lines;
    std::size_t start = 0;
    while (start <= s.size()) {
        const std::size_t nl = s.find('\n', start);
        if (nl == std::string_view::npos) {
            lines.push_back(s.substr(start));
            break;
        }
        lines.push_back(s.substr(start, nl - start));
        start = nl + 1;
    }
    return lines;
}

// One-line form: "<email><sep><key>" where sep is a comma and/or whitespace. Returns false when the first token is
// not an e-mail address or nothing follows it.
bool splitOneLine(std::string_view line, std::string_view* email, std::string_view* rest) {
    const std::size_t sep = line.find_first_of(", \t");
    if (sep == std::string_view::npos) return false;
    const std::string_view first = line.substr(0, sep);
    if (!looksLikeEmail(first)) return false;
    std::string_view r = line.substr(sep);
    while (!r.empty() && (r.front() == ',' || r.front() == ' ' || r.front() == '\t')) r.remove_prefix(1);
    if (r.empty()) return false;
    *email = first;
    *rest = r;
    return true;
}

std::string lineText(int line) { return "line " + std::to_string(line); }
}  // namespace

// MG-4060: the one shape check of a Claude key; no second list here.
Result<std::string> validateApiKeyShape(std::string_view raw) { return validateClaudeKey(raw); }

bool looksLikeEmail(std::string_view t) {
    if (t.empty() || t.size() > 254) return false;
    const std::size_t at = t.find('@');
    if (at == std::string_view::npos || at == 0 || t.find('@', at + 1) != std::string_view::npos) return false;
    for (char c : t) {
        const auto u = static_cast<unsigned char>(c);
        if (u <= 0x20 || u >= 0x7f || c == ',' || c == '"' || c == '\'' || c == '<' || c == '>' || c == ';') return false;
    }
    const std::string_view domain = t.substr(at + 1);
    const std::size_t dot = domain.find('.');
    return dot != std::string_view::npos && dot > 0 && domain.back() != '.';
}

std::string maskApiKey(std::string_view key) {
    key = trim(key);
    if (key.empty()) return "(none)";
    const std::string_view last = key.size() > 4 ? key.substr(key.size() - 4) : std::string_view();
    const bool anthropic = key.substr(0, 7) == "sk-ant-";
    return std::string(anthropic ? "sk-ant-" : "") + kEllipsis + std::string(last);
}

void wipeString(std::string& s) {
    volatile char* p = s.data();
    for (std::size_t i = 0; i < s.size(); ++i) p[i] = 0;
    s.clear();
    s.shrink_to_fit();
}

namespace {
constexpr std::size_t kSaltLength = 32;
std::string newSalt() {
    std::random_device source;
    std::string out;
    while (out.size() < kSaltLength) {
        char part[9];
        std::snprintf(part, sizeof part, "%08x", static_cast<unsigned>(source()));
        out += part;
    }
    return out;
}
std::string accountSum(const std::string& salt, const PayingAccount& a) {
    std::string all;
    for (const std::string* part : {&salt, &a.name, &a.key}) all += std::to_string(part->size()) + ":" + *part;
    const std::string sum = sha256Hex(all);
    wipeString(all);
    return sum;
}
}  // namespace

std::string accountMark(const PayingAccount& a) {
    const std::string salt = newSalt();
    return salt + ":" + accountSum(salt, a);
}

ShownAccount shownAccount(const PayingAccount& a) { return {a.name, a.key.empty() ? std::string() : accountMark(a)}; }

bool sameAccount(const std::string& mark, const PayingAccount& now) {
    if (now.key.empty() || mark.size() <= kSaltLength || mark[kSaltLength] != ':') return false;
    return mark.substr(kSaltLength + 1) == accountSum(mark.substr(0, kSaltLength), now);
}

KeyFileParse parseKeyFile(std::string_view text) {
    KeyFileParse out;
    if (text.size() > kMaxKeyFileBytes) {
        out.issues.push_back({0, "keyfile.too_large", "the key file is larger than 64 KiB; nothing was loaded"});
        return out;
    }
    const auto lines = splitLines(stripBom(text));
    std::optional<std::pair<std::string, int>> pendingEmail;  // e-mail text and its line
    auto missingKey = [&] {
        if (pendingEmail)
            out.issues.push_back({pendingEmail->second, "keyfile.missing_key", "an e-mail line without a key line; block skipped"});
        pendingEmail.reset();
    };
    auto add = [&](std::string email, std::string_view rawKey, int emailLine, int keyLine) {
        auto v = validateApiKeyShape(rawKey);
        if (!v) {
            out.issues.push_back({keyLine, "keyfile.invalid_key", "the key for " + email + " is not usable (" + v.error().code + ": " + v.error().message + ")"});
            return;
        }
        for (const auto& a : out.accounts) {
            if (sameEmail(a.email, email)) {
                out.issues.push_back({emailLine, "keyfile.duplicate_email", "the account " + email + " is listed again; the first entry (" +
                                                                                lineText(a.emailLine) + ") is used"});
                return;
            }
            if (a.key == v.value()) {
                out.issues.push_back({keyLine, "keyfile.duplicate_key", "the key for " + email + " repeats the key of " + a.email + "; skipped"});
                return;
            }
        }
        if (out.accounts.size() >= kMaxKeyFileAccounts) {
            out.issues.push_back({emailLine, "keyfile.too_many_accounts", "more than 64 accounts; the rest are ignored"});
            return;
        }
        registerSessionSecret(v.value());
        out.accounts.push_back({std::move(email), v.value(), emailLine, keyLine});
    };
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const int n = static_cast<int>(i) + 1;
        const std::string_view line = trim(lines[i]);
        if (line.empty()) {
            missingKey();
            continue;
        }
        if (line.front() == '#') continue;
        std::string_view email, rest;
        if (splitOneLine(line, &email, &rest)) {
            missingKey();
            add(std::string(email), rest, n, n);
            continue;
        }
        if (looksLikeEmail(line)) {
            missingKey();
            pendingEmail = std::make_pair(std::string(line), n);
            continue;
        }
        if (pendingEmail) {
            auto e = std::move(*pendingEmail);
            pendingEmail.reset();
            add(std::move(e.first), line, e.second, n);
        } else {
            out.issues.push_back({n, "keyfile.key_without_email", "a line that is neither an e-mail address nor the key line after one; skipped"});
        }
    }
    missingKey();
    return out;
}

std::string describeIssues(const std::vector<KeyFileIssue>& issues) {
    std::string s;
    for (const auto& i : issues) {
        if (!s.empty()) s += '\n';
        s += (i.line > 0 ? lineText(i.line) + ": " : std::string("file: ")) + i.code + ": " + i.message;
    }
    return s;
}

Result<std::string> upsertKeyFileAccount(std::string_view text, std::string_view emailIn, std::string_view keyIn) {
    const std::string_view email = trim(emailIn);
    if (!looksLikeEmail(email)) return Result<std::string>::fail("keyfile.bad_email", "enter the account's e-mail address");
    auto key = validateApiKeyShape(keyIn);
    if (!key) return key.error();
    const bool bom = stripBom(text).size() != text.size();
    const std::string_view body = stripBom(text);
    const std::string eol = body.find("\r\n") != std::string_view::npos ? "\r\n" : "\n";
    std::vector<std::string> lines;
    for (auto l : splitLines(body)) {
        if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
        lines.emplace_back(l);
    }
    while (!lines.empty() && trim(lines.back()).empty()) lines.pop_back();  // trailing blank lines
    const KeyFileParse parsed = parseKeyFile(text);
    bool replaced = false;
    for (const auto& a : parsed.accounts) {
        if (!sameEmail(a.email, email)) continue;
        const auto idx = static_cast<std::size_t>(a.keyLine - 1);
        if (idx < lines.size()) {
            lines[idx] = a.emailLine == a.keyLine ? a.email + " " + key.value() : key.value();
            replaced = true;
        }
        break;
    }
    if (!replaced) {
        if (!lines.empty()) lines.emplace_back();
        lines.emplace_back(email);
        lines.push_back(key.value());
    }
    std::string out = bom ? "\xEF\xBB\xBF" : "";
    for (const auto& l : lines) out += l + eol;
    registerSessionSecret(key.value());
    return out;
}

// ---------------- precedence ----------------
std::string keySourceName(KeySource s) {
    switch (s) {
        case KeySource::ExplicitSelection: return "explicit-selection";
        case KeySource::KeyFileFirst: return "key-file-first";
        case KeySource::CredentialManager: return "credential-manager";
        case KeySource::KeyRing: return "key-ring";
        case KeySource::None: break;
    }
    return "none";
}

ConnectKeyPlan connectKeyPlan(std::string_view ringLabel, bool ringHasKey) {
    if (ringLabel.empty()) return {};
    ConnectKeyPlan plan;
    plan.oldRoute = false;
    if (!validateKeyLabel(ringLabel).ok())
        plan.refusal = Status::fail("connect.ring_label_invalid", "the stored key-ring label (" + std::to_string(ringLabel.size()) +
                                                                      " characters) is not a valid label; choose the key again");
    else if (!ringHasKey)
        plan.refusal = Status::fail("connect.ring_key_missing", "the key ring holds no key under the label " + std::string(ringLabel) +
                                                                    "; nothing was sent and no other key is used");
    else
        plan.source = KeySource::KeyRing;
    return plan;
}

KeySelection resolveKeySelection(const std::vector<KeyAccount>& accounts, std::string_view explicitSelection, bool credentialManagerHasKey) {
    KeySelection sel;
    const std::string_view want = trim(explicitSelection);
    if (!want.empty()) {
        if (want == kCredentialManagerAccount) {
            if (credentialManagerHasKey) {
                sel.source = KeySource::ExplicitSelection;
                return sel;
            }
            sel.note = "the selected Credential Manager key is not stored any more";
        } else {
            for (std::size_t i = 0; i < accounts.size(); ++i)
                if (sameEmail(accounts[i].email, want)) {
                    sel.source = KeySource::ExplicitSelection;
                    sel.index = static_cast<int>(i);
                    sel.email = accounts[i].email;
                    return sel;
                }
            sel.note = "the selected account " + std::string(want) + " is not in the key file";
        }
    }
    if (!accounts.empty()) {
        sel.source = KeySource::KeyFileFirst;
        sel.index = 0;
        sel.email = accounts.front().email;
    } else if (credentialManagerHasKey) {
        sel.source = KeySource::CredentialManager;
    }
    return sel;
}

// ---------------- pool ----------------
AccountPool::~AccountPool() { clear(); }

void AccountPool::setAccounts(std::vector<KeyAccount> accounts) {
    std::lock_guard lock(m_);
    for (auto& a : accounts_) wipeString(a.key);
    accounts_ = std::move(accounts);
    for (const auto& a : accounts_) registerSessionSecret(a.key);
    unusable_.assign(accounts_.size(), false);
    active_ = -1;
    exhausted_ = false;
}
void AccountPool::clear() { setAccounts({}); }
int AccountPool::size() const {
    std::lock_guard lock(m_);
    return static_cast<int>(accounts_.size());
}
std::vector<std::string> AccountPool::emails() const {
    std::lock_guard lock(m_);
    std::vector<std::string> out;
    for (const auto& a : accounts_) out.push_back(a.email);
    return out;
}
std::vector<std::string> AccountPool::maskedKeys() const {
    std::lock_guard lock(m_);
    std::vector<std::string> out;
    for (const auto& a : accounts_) out.push_back(a.masked());
    return out;
}
bool AccountPool::selectIndex(int index) {
    std::lock_guard lock(m_);
    if (index < -1 || index >= static_cast<int>(accounts_.size())) return false;
    active_ = index;
    exhausted_ = false;
    if (index >= 0) unusable_[static_cast<std::size_t>(index)] = false;
    return true;
}
bool AccountPool::selectEmail(std::string_view email) {
    int found = -1;
    {
        std::lock_guard lock(m_);
        for (std::size_t i = 0; i < accounts_.size(); ++i)
            if (sameEmail(accounts_[i].email, trim(email))) found = static_cast<int>(i);
    }
    return found >= 0 && selectIndex(found);
}
int AccountPool::activeIndex() const {
    std::lock_guard lock(m_);
    return active_;
}
std::string AccountPool::activeEmail() const {
    std::lock_guard lock(m_);
    return active_ >= 0 ? accounts_[static_cast<std::size_t>(active_)].email : std::string();
}
std::string AccountPool::nameOf(const std::string& mark) const {
    std::lock_guard lock(m_);
    for (const KeyAccount& a : accounts_) {
        PayingAccount p{a.email, a.key};
        const bool fits = sameAccount(mark, p);
        wipeString(p.key);
        if (fits) return p.name;
    }
    return {};
}

std::optional<PayingAccount> AccountPool::activeAccount() const {
    std::lock_guard lock(m_);
    if (active_ < 0) return std::nullopt;
    const KeyAccount& a = accounts_[static_cast<std::size_t>(active_)];
    return PayingAccount{a.email, a.key};
}
std::optional<std::string> AccountPool::activeKey() const {
    std::lock_guard lock(m_);
    if (active_ < 0) return std::nullopt;
    return accounts_[static_cast<std::size_t>(active_)].key;
}
std::optional<std::string> AccountPool::keyFor(std::string_view email) const {
    std::lock_guard lock(m_);
    for (const auto& a : accounts_)
        if (sameEmail(a.email, trim(email))) return a.key;
    return std::nullopt;
}
bool AccountPool::isUnusable(int index) const {
    std::lock_guard lock(m_);
    return index >= 0 && index < static_cast<int>(unusable_.size()) && unusable_[static_cast<std::size_t>(index)];
}
std::optional<int> AccountPool::failoverFromActive() {
    std::lock_guard lock(m_);
    if (active_ < 0) return std::nullopt;
    unusable_[static_cast<std::size_t>(active_)] = true;
    const int n = static_cast<int>(accounts_.size());
    for (int step = 1; step < n; ++step) {
        const int i = (active_ + step) % n;
        if (!unusable_[static_cast<std::size_t>(i)]) {
            active_ = i;
            return i;
        }
    }
    active_ = -1;
    exhausted_ = true;
    return std::nullopt;
}
bool AccountPool::exhausted() const {
    std::lock_guard lock(m_);
    return exhausted_;
}

// ---------------- failover ----------------
bool isUnusableKeyFailure(FailureKind k) { return k == FailureKind::Authentication || k == FailureKind::Permission; }
bool isUsageLimitFailure(FailureKind k) { return k == FailureKind::RateLimited || k == FailureKind::SpendLimit || k == FailureKind::Overloaded; }

namespace {
std::string limitName(FailureKind k) {
    switch (k) {
        case FailureKind::RateLimited: return "a rate limit";
        case FailureKind::SpendLimit: return "a spend limit";
        case FailureKind::Overloaded: return "an overloaded API (529)";
        default: return failureKindName(k);
    }
}
std::string statusText(const ProviderFailure& f) {
    return f.httpStatus > 0 ? "HTTP " + std::to_string(f.httpStatus) + " " + failureKindName(f.kind) : failureKindName(f.kind);
}
}  // namespace

void AccountFailoverProvider::emitNotice(AccountNotice n) {
    notices_.push_back(n);
    if (sink_) sink_(notices_.back());
}

StructuredResponse AccountFailoverProvider::send(const StructuredRequest& req) {
    const int maxSwitches = std::max(0, pool_.size() - 1);
    std::int64_t lookupMs = 0;  // MG-1356: the key lookups of every attempt, excluded from latency by the timers
    for (int switches = 0;; ++switches) {
        const int index = pool_.activeIndex();
        const std::string email = pool_.activeEmail();
        StructuredResponse r = inner_.send(req);
        lookupMs += r.credentialReadMs;
        r.credentialReadMs = lookupMs;
        if (r.ok || index < 0) return r;  // success, or the Credential Manager key: no account policy applies
        const ProviderFailure& f = r.failure;
        if (isUnusableKeyFailure(f.kind)) {
            const auto next = switches < maxSwitches ? pool_.failoverFromActive() : std::nullopt;
            if (next) {
                AccountNotice n;
                n.kind = AccountNoticeKind::Switched;
                n.fromEmail = email;
                n.toEmail = pool_.activeEmail();
                n.failure = f.kind;
                n.httpStatus = f.httpStatus;
                n.text = "The key of account " + email + " was rejected (" + statusText(f) + "); switched automatically to " + n.toEmail + ".";
                emitNotice(std::move(n));
                continue;
            }
            if (pool_.activeIndex() >= 0) (void)pool_.failoverFromActive();  // bound reached: mark this one too
            AccountNotice n;
            n.kind = AccountNoticeKind::Exhausted;
            n.fromEmail = email;
            n.failure = f.kind;
            n.httpStatus = f.httpStatus;
            n.text = "The key of account " + email + " was rejected (" + statusText(f) +
                     "); no other usable account is left in the key file. Fix the keys or choose another key source.";
            emitNotice(std::move(n));
            r.failure.message += " (every key-file account was rejected)";
            return r;
        }
        if (isUsageLimitFailure(f.kind)) {
            AccountNotice n;
            n.kind = AccountNoticeKind::LimitReached;
            n.fromEmail = email;
            n.failure = f.kind;
            n.httpStatus = f.httpStatus;
            n.retryAfterMs = f.retryAfterMs;
            n.text = "Account " + email + " reached " + limitName(f.kind) + " (" + statusText(f) + ")";
            if (f.retryAfterMs >= 0) n.text += "; the API asks to retry after " + std::to_string((f.retryAfterMs + 999) / 1000) + " s";
            n.text += ". Not switching accounts automatically: wait, or use Switch account in the Models panel.";
            emitNotice(std::move(n));
            r.failure.message += " (usage limit of the active account; no automatic account switch)";
            return r;
        }
        return r;
    }
}

}  // namespace mg::ai
