// MG-169/MG-172 amendment (owner decision 2026-11-30): key-file parser, masking, precedence, account pool, failover
// policy (unusable keys switch, usage limits never do), redaction of loaded keys and per-account ledger attribution.
// Core only (no Qt network objects); every key below is an obviously fake fixture containing FAKE.
#include "mg_test_main.h"
#include <QtTest>
#include <string>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/privacy.h"

using namespace mg;
using namespace mg::ai;

namespace {
const std::string kKeyA = "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-A111";
const std::string kKeyB = "sk-ant-api03-FAKEFAKEFAKE-bbbbbbbbbbbbbbbbbbbb-B222";
const std::string kKeyC = "sk-ant-zz99-FAKEFAKEFAKE-cccccccccccccccccccc-C333";  // unfamiliar prefix: accepted
const std::string kOther = "custom-FAKE-provider-key-0123456789-D444";          // no sk-ant- prefix: accepted

bool containsAnyKey(const std::string& s) {
    for (const auto* k : {&kKeyA, &kKeyB, &kKeyC, &kOther})
        if (s.find(*k) != std::string::npos || s.find(k->substr(12, 16)) != std::string::npos) return true;
    return false;
}

// Provider whose outcome depends on the key the pool currently exposes (as the Claude adapter reads it per send).
class KeyedProvider : public ModelProvider {
public:
    explicit KeyedProvider(AccountPool& pool) : pool_(pool) {}
    std::map<std::string, ProviderFailure> failures;  // key -> failure; missing = success
    std::map<std::string, std::int64_t> lookupMs;     // key -> time its lookup took; missing = 0
    std::vector<std::string> usedKeys;
    std::string name() const override { return "keyed-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest&) override {
        const auto k = pool_.activeKey();
        usedKeys.push_back(k.value_or(""));
        StructuredResponse r;
        r.providerName = name();
        r.isMock = true;
        if (const auto ms = lookupMs.find(k.value_or("")); ms != lookupMs.end()) r.credentialReadMs = ms->second;
        auto it = failures.find(k.value_or(""));
        if (it != failures.end()) {
            r.failure = it->second;
            return r;
        }
        if (!k) {  // as the Claude adapter: no key, nothing sent
            r.failure = makeFailure(FailureKind::CredentialMissing, "claude.credential_missing", "no Claude API key is available");
            return r;
        }
        r.ok = true;
        r.text = "ok";
        r.usage.inputTokens = 10;
        r.usage.outputTokens = 5;
        r.usage.reported = true;
        return r;
    }

private:
    AccountPool& pool_;
};

StructuredRequest request() {
    StructuredRequest r;
    r.model = "test-model";
    r.turns = {{"user", "hello"}};
    r.maxTokens = 16;
    return r;
}

std::vector<KeyAccount> threeAccounts() {
    return parseKeyFile("alice@example.com\n" + kKeyA + "\n\nbob@example.com\n" + kKeyB + "\n\ncarol@example.com\n" + kKeyC + "\n").accounts;
}

struct NoSleepClock : BudgetClock {
    std::int64_t now = 0;
    std::int64_t nowMs() override { return now; }
    bool sleepMs(std::int64_t ms, const std::atomic<bool>& cancel) override {
        now += ms;
        return !cancel.load();
    }
};
}  // namespace

class TestKeyAccounts : public QObject {
    Q_OBJECT
private slots:
    void parsesBlocksWithCrlfBomCommentsAndTrailingBlanks();
    void parsesOneLineForms();
    void malformedBlocksAreReportedByLineWithoutKeyText();
    void unfamiliarPrefixesAreAccepted();
    void maskingShowsOnlyTheLastFour();
    void oversizedFileLoadsNothing();
    void upsertPreservesOtherLines();
    void precedence();
    void poolFailoverOrderAndExhaustion();
    void failoverOn401MovesToNextAccount();
    void failoverOn403MovesToNextAccount();
    void everyAccountRejectedStops();
    void usageLimitsNeverSwitchAccounts();
    void credentialManagerKeyPassesThrough();
    void loadedKeysAreRedacted();
    void ledgerAttributesAttemptsPerAccount();
    void failoverAddsEveryKeyLookup();
};

void TestKeyAccounts::parsesBlocksWithCrlfBomCommentsAndTrailingBlanks() {
    const std::string text = "\xEF\xBB\xBF# owner key file\r\n  alice@example.com  \r\n" + kKeyA + "  \r\n\r\n# second\r\nbob@example.com\r\n\t" + kKeyB +
                             "\r\n\r\n\r\n";
    const auto p = parseKeyFile(text);
    QVERIFY2(p.issues.empty(), describeIssues(p.issues).c_str());
    QCOMPARE(int(p.accounts.size()), 2);
    QCOMPARE(p.accounts[0].email, std::string("alice@example.com"));
    QCOMPARE(p.accounts[0].key, kKeyA);
    QCOMPARE(p.accounts[0].emailLine, 2);
    QCOMPARE(p.accounts[0].keyLine, 3);
    QCOMPARE(p.accounts[1].email, std::string("bob@example.com"));
    QCOMPARE(p.accounts[1].key, kKeyB);
    QCOMPARE(p.accounts[1].keyLine, 7);
    // LF only, no trailing newline
    const auto lf = parseKeyFile("alice@example.com\n" + kKeyA);
    QCOMPARE(int(lf.accounts.size()), 1);
    QVERIFY(lf.issues.empty());
}

void TestKeyAccounts::parsesOneLineForms() {
    const auto p = parseKeyFile("alice@example.com " + kKeyA + "\nbob@example.com," + kKeyB + "\ncarol@example.com, \t" + kKeyC + "\n");
    QVERIFY2(p.issues.empty(), describeIssues(p.issues).c_str());
    QCOMPARE(int(p.accounts.size()), 3);
    QCOMPARE(p.accounts[1].email, std::string("bob@example.com"));
    QCOMPARE(p.accounts[1].key, kKeyB);
    QCOMPARE(p.accounts[2].key, kKeyC);
    QCOMPARE(p.accounts[2].emailLine, 3);
    QCOMPARE(p.accounts[2].keyLine, 3);
}

void TestKeyAccounts::malformedBlocksAreReportedByLineWithoutKeyText() {
    const std::string text = "lonely@example.com\n"          // 1: no key line (blank follows)
                             "\n"                             // 2
                             + kKeyA + "\n"                   // 3: key without e-mail
                             "\n"                             // 4
                             "short@example.com\n"            // 5
                             "sk-ant-FAKE\n"                  // 6: too short
                             "\n"                             // 7
                             "spaced@example.com\n"           // 8
                             "sk-ant-api03-FAKE key with spaces-0000\n"  // 9: bad characters
                             "\n"                             // 10
                             "alice@example.com\n" + kKeyB + "\n"        // 11-12: valid
                             "\n"
                             "ALICE@example.com\n" + kKeyC + "\n"        // 14-15: duplicate e-mail
                             "\n"
                             "dave@example.com\n" + kKeyB + "\n"         // 17-18: duplicate key
                             "eve@example.com\n";                        // 19: missing key at end of file
    const auto p = parseKeyFile(text);
    QCOMPARE(int(p.accounts.size()), 1);
    QCOMPARE(p.accounts[0].email, std::string("alice@example.com"));
    std::map<std::string, int> codes;
    for (const auto& i : p.issues) codes[i.code] = i.line;
    QCOMPARE(codes["keyfile.missing_key"], 19);  // last one wins in the map; the first is checked below
    QCOMPARE(p.issues.front().code, std::string("keyfile.missing_key"));
    QCOMPARE(p.issues.front().line, 1);
    QCOMPARE(codes["keyfile.key_without_email"], 3);
    QCOMPARE(codes["keyfile.duplicate_email"], 14);
    QCOMPARE(codes["keyfile.duplicate_key"], 18);
    int invalid = 0;
    for (const auto& i : p.issues)
        if (i.code == "keyfile.invalid_key") {
            ++invalid;
            QVERIFY(i.line == 6 || i.line == 9);
        }
    QCOMPARE(invalid, 2);
    const std::string all = describeIssues(p.issues);
    QVERIFY2(!containsAnyKey(all), all.c_str());
    QVERIFY(all.find("FAKE") == std::string::npos);  // not even the malformed key text is echoed
    QVERIFY(all.find("line 6") != std::string::npos);
}

void TestKeyAccounts::unfamiliarPrefixesAreAccepted() {
    const auto p = parseKeyFile("carol@example.com\n" + kKeyC + "\n\nother@example.com\n" + kOther + "\n");
    QCOMPARE(int(p.accounts.size()), 2);
    QVERIFY(validateApiKeyShape(kOther).ok());
    QCOMPARE(validateApiKeyShape("  ").error().code, std::string("cred.empty"));
    QCOMPARE(validateApiKeyShape(std::string(513, 'x')).error().code, std::string("cred.too_long"));
}

void TestKeyAccounts::maskingShowsOnlyTheLastFour() {
    QCOMPARE(maskApiKey(kKeyA), std::string("sk-ant-\xE2\x80\xA6" "A111"));
    QCOMPARE(maskApiKey(kOther), std::string("\xE2\x80\xA6" "D444"));
    QCOMPARE(maskApiKey(""), std::string("(none)"));
    KeyAccount a{"alice@example.com", kKeyB, 1, 2};
    QVERIFY(!containsAnyKey(a.masked()));
}

void TestKeyAccounts::oversizedFileLoadsNothing() {
    std::string big(kMaxKeyFileBytes + 1, '#');
    const auto p = parseKeyFile(big);
    QVERIFY(p.accounts.empty());
    QCOMPARE(p.issues.front().code, std::string("keyfile.too_large"));
}

void TestKeyAccounts::upsertPreservesOtherLines() {
    const std::string text = "# my accounts\r\nalice@example.com\r\n" + kKeyA + "\r\n\r\nbob@example.com " + kKeyB + "\r\n";
    auto r = upsertKeyFileAccount(text, "Alice@Example.com", kKeyC);
    QVERIFY(r.ok());
    QVERIFY(r.value().find("# my accounts\r\n") == 0);
    QVERIFY(r.value().find(kKeyA) == std::string::npos);
    QVERIFY(r.value().find(kKeyC) != std::string::npos);
    auto p = parseKeyFile(r.value());
    QCOMPARE(int(p.accounts.size()), 2);
    QCOMPARE(p.accounts[0].key, kKeyC);
    r = upsertKeyFileAccount(r.value(), "bob@example.com", kKeyA);  // one-line form rewritten in place
    QVERIFY(r.ok());
    p = parseKeyFile(r.value());
    QCOMPARE(p.accounts[1].key, kKeyA);
    QCOMPARE(p.accounts[1].emailLine, p.accounts[1].keyLine);
    r = upsertKeyFileAccount(r.value(), "dave@example.com", kKeyB);  // appended as a new block
    QVERIFY(r.ok());
    p = parseKeyFile(r.value());
    QVERIFY2(p.issues.empty(), describeIssues(p.issues).c_str());
    QCOMPARE(int(p.accounts.size()), 3);
    QCOMPARE(p.accounts[2].email, std::string("dave@example.com"));
    QVERIFY(r.value().find("\n") == r.value().find("\r\n") + 1);  // CRLF kept
    const auto fresh = upsertKeyFileAccount("", "new@example.com", kKeyA);
    QCOMPARE(fresh.value(), "new@example.com\n" + kKeyA + "\n");
    QCOMPARE(upsertKeyFileAccount(text, "not-an-email", kKeyA).error().code, std::string("keyfile.bad_email"));
    const auto bad = upsertKeyFileAccount(text, "x@example.com", "sk-ant-FAKE");
    QCOMPARE(bad.error().code, std::string("cred.too_short"));
    QVERIFY(bad.error().message.find("FAKE") == std::string::npos);
}

void TestKeyAccounts::precedence() {
    const auto accounts = threeAccounts();
    // explicit selection > first key-file account > Credential Manager
    auto s = resolveKeySelection(accounts, "bob@example.com", true);
    QCOMPARE(s.source, KeySource::ExplicitSelection);
    QCOMPARE(s.index, 1);
    s = resolveKeySelection(accounts, "BOB@example.com", false);
    QCOMPARE(s.index, 1);
    s = resolveKeySelection(accounts, "", true);
    QCOMPARE(s.source, KeySource::KeyFileFirst);
    QCOMPARE(s.index, 0);
    QCOMPARE(s.email, std::string("alice@example.com"));
    s = resolveKeySelection({}, "", true);
    QCOMPARE(s.source, KeySource::CredentialManager);
    QCOMPARE(s.index, -1);
    s = resolveKeySelection({}, "", false);
    QCOMPARE(s.source, KeySource::None);
    s = resolveKeySelection(accounts, kCredentialManagerAccount, true);
    QCOMPARE(s.source, KeySource::ExplicitSelection);
    QCOMPARE(s.index, -1);
    s = resolveKeySelection(accounts, kCredentialManagerAccount, false);  // stale: falls through with a note
    QCOMPARE(s.source, KeySource::KeyFileFirst);
    QVERIFY(!s.note.empty());
    s = resolveKeySelection(accounts, "gone@example.com", true);
    QCOMPARE(s.source, KeySource::KeyFileFirst);
    QVERIFY(s.note.find("gone@example.com") != std::string::npos);
    QCOMPARE(keySourceName(KeySource::KeyFileFirst), std::string("key-file-first"));
}

void TestKeyAccounts::poolFailoverOrderAndExhaustion() {
    AccountPool pool;
    pool.setAccounts(threeAccounts());
    QCOMPARE(pool.activeIndex(), -1);
    QVERIFY(pool.selectEmail("bob@example.com"));
    QCOMPARE(pool.activeKey().value(), kKeyB);
    QCOMPARE(pool.failoverFromActive().value(), 2);  // next in file order
    QVERIFY(pool.isUnusable(1));
    QCOMPARE(pool.failoverFromActive().value(), 0);  // wraps around
    QVERIFY(!pool.failoverFromActive().has_value());  // nothing usable left
    QVERIFY(pool.exhausted());
    QCOMPARE(pool.activeIndex(), -1);
    QVERIFY(!pool.activeKey().has_value());
    QVERIFY(pool.selectIndex(1));  // a manual switch clears the mark and the exhausted state
    QVERIFY(!pool.isUnusable(1) && !pool.exhausted());
    QVERIFY(!pool.selectIndex(7));
    QVERIFY(!pool.selectEmail("nobody@example.com"));
    for (const auto& m : pool.maskedKeys()) QVERIFY(!containsAnyKey(m));
}

void TestKeyAccounts::failoverOn401MovesToNextAccount() {
    AccountPool pool;
    pool.setAccounts(threeAccounts());
    pool.selectIndex(0);
    KeyedProvider inner(pool);
    inner.failures[kKeyA] = makeFailure(FailureKind::Authentication, "claude.authentication_error", "HTTP 401 authentication_error: invalid x-api-key", 401);
    std::vector<AccountNotice> sunk;
    AccountFailoverProvider p(inner, pool, [&](const AccountNotice& n) { sunk.push_back(n); });
    const auto r = p.send(request());
    QVERIFY(r.ok);
    QCOMPARE(int(inner.usedKeys.size()), 2);
    QCOMPARE(inner.usedKeys[0], kKeyA);
    QCOMPARE(inner.usedKeys[1], kKeyB);
    QCOMPARE(pool.activeEmail(), std::string("bob@example.com"));
    QCOMPARE(int(sunk.size()), 1);
    QCOMPARE(sunk[0].kind, AccountNoticeKind::Switched);
    QCOMPARE(sunk[0].fromEmail, std::string("alice@example.com"));
    QCOMPARE(sunk[0].toEmail, std::string("bob@example.com"));
    QVERIFY(sunk[0].text.find("alice@example.com") != std::string::npos && sunk[0].text.find("bob@example.com") != std::string::npos);
    QVERIFY(!containsAnyKey(sunk[0].text));
    // the rejected account stays skipped for the rest of the session
    QVERIFY(pool.isUnusable(0));
}

void TestKeyAccounts::failoverOn403MovesToNextAccount() {
    AccountPool pool;
    pool.setAccounts(threeAccounts());
    pool.selectIndex(1);
    KeyedProvider inner(pool);
    inner.failures[kKeyB] = makeFailure(FailureKind::Permission, "claude.permission_error", "HTTP 403 permission_error", 403);
    AccountFailoverProvider p(inner, pool);
    QVERIFY(p.send(request()).ok);
    QCOMPARE(pool.activeEmail(), std::string("carol@example.com"));
    QCOMPARE(int(p.notices().size()), 1);
    QCOMPARE(p.notices()[0].httpStatus, 403);
}

void TestKeyAccounts::everyAccountRejectedStops() {
    AccountPool pool;
    pool.setAccounts(threeAccounts());
    pool.selectIndex(0);
    KeyedProvider inner(pool);
    for (const auto& k : {kKeyA, kKeyB, kKeyC}) inner.failures[k] = makeFailure(FailureKind::Authentication, "claude.authentication_error", "HTTP 401", 401);
    AccountFailoverProvider p(inner, pool);
    const auto r = p.send(request());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Authentication);
    QCOMPARE(int(inner.usedKeys.size()), 3);  // each account tried once, no loop
    QCOMPARE(int(p.notices().size()), 3);
    QCOMPARE(p.notices().back().kind, AccountNoticeKind::Exhausted);
    QVERIFY(pool.exhausted());
    QVERIFY(!containsAnyKey(r.failure.message));
    QVERIFY(!p.send(request()).ok);  // nothing usable: the inner provider sees no key at all
    QCOMPARE(inner.usedKeys.back(), std::string());
}

void TestKeyAccounts::usageLimitsNeverSwitchAccounts() {
    struct Case {
        ProviderFailure f;
        bool retryTime;
    };
    const Case cases[] = {
        {makeFailure(FailureKind::RateLimited, "claude.rate_limit_error", "HTTP 429 rate_limit_error", 429, 30000), true},
        {makeFailure(FailureKind::RateLimited, "claude.rate_limit_error", "HTTP 429 rate_limit_error (ramp)", 429), false},
        {makeFailure(FailureKind::SpendLimit, "claude.rate_limit_error", "HTTP 429 (enforced_spend_limit_reached)", 429), false},
        {makeFailure(FailureKind::SpendLimit, "claude.invalid_request_error", "HTTP 400 You have reached your specified API usage limits", 400), false},
        {makeFailure(FailureKind::Overloaded, "claude.overloaded_error", "HTTP 529 overloaded_error", 529, 5000), true},
    };
    for (const auto& c : cases) {
        AccountPool pool;
        pool.setAccounts(threeAccounts());
        pool.selectIndex(0);
        KeyedProvider inner(pool);
        inner.failures[kKeyA] = c.f;
        AccountFailoverProvider p(inner, pool);
        const auto r = p.send(request());
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.kind, c.f.kind);
        QCOMPARE(int(inner.usedKeys.size()), 1);           // no second account was tried
        QCOMPARE(pool.activeEmail(), std::string("alice@example.com"));
        QVERIFY(!pool.isUnusable(0));
        QCOMPARE(int(p.notices().size()), 1);
        const auto& n = p.notices()[0];
        QCOMPARE(n.kind, AccountNoticeKind::LimitReached);
        QCOMPARE(n.fromEmail, std::string("alice@example.com"));
        QVERIFY(n.text.find("alice@example.com") != std::string::npos);
        QVERIFY(n.text.find("Switch account") != std::string::npos);
        QCOMPARE(n.text.find("retry after") != std::string::npos, c.retryTime);
        if (c.retryTime) QVERIFY(n.text.find(std::to_string(c.f.retryAfterMs / 1000) + " s") != std::string::npos);
        QVERIFY(r.failure.message.find("no automatic account switch") != std::string::npos);
        QVERIFY(r.failure.message.find("alice@") == std::string::npos);  // e-mails stay out of failure text
    }
}

void TestKeyAccounts::credentialManagerKeyPassesThrough() {
    AccountPool pool;
    pool.setAccounts(threeAccounts());
    pool.selectIndex(-1);  // the Credential Manager key is in use
    KeyedProvider inner(pool);
    inner.failures[""] = makeFailure(FailureKind::Authentication, "claude.authentication_error", "HTTP 401", 401);
    AccountFailoverProvider p(inner, pool);
    QVERIFY(!p.send(request()).ok);
    QCOMPARE(int(inner.usedKeys.size()), 1);
    QVERIFY(p.notices().empty());
    QCOMPARE(pool.activeIndex(), -1);
}

void TestKeyAccounts::loadedKeysAreRedacted() {
    const auto p = parseKeyFile("other@example.com\n" + kOther + "\n");
    QCOMPARE(int(p.accounts.size()), 1);
    const std::string text = "diagnostic: key " + kOther + " failed; also " + kKeyC;
    const std::string red = redactText(text, PrivacyPolicy{});
    QVERIFY2(!containsAnyKey(red), red.c_str());
    QVERIFY(red.find("[secret]") != std::string::npos);
    bool registered = false;
    for (const auto& s : sessionSecrets()) registered = registered || s == kOther;
    QVERIFY(registered);
}

void TestKeyAccounts::ledgerAttributesAttemptsPerAccount() {
    AccountPool pool;
    pool.setAccounts(threeAccounts());
    pool.selectIndex(0);
    KeyedProvider inner(pool);
    inner.failures[kKeyA] = makeFailure(FailureKind::Authentication, "claude.authentication_error", "HTTP 401", 401);
    NoSleepClock clock;
    BudgetedProvider budget(inner, BudgetLimits{}, PriceTable{}, {}, &clock);
    budget.setAccountLabel([&pool] { return pool.activeEmail(); });
    AccountFailoverProvider p(budget, pool);
    QVERIFY(p.send(request()).ok);
    const auto per = budget.ledger().perAccount();
    QCOMPARE(int(per.size()), 2);
    QCOMPARE(per.at("alice@example.com").attempts, 1);
    QCOMPARE(per.at("alice@example.com").failures, 1);
    QCOMPARE(per.at("bob@example.com").attempts, 1);
    QCOMPARE(per.at("bob@example.com").failures, 0);
    QCOMPARE(per.at("bob@example.com").inputTokens, std::int64_t(10));
    const std::string sum = budget.ledger().summary();
    QVERIFY(sum.find("account=alice@example.com") != std::string::npos);
    QVERIFY(sum.find("account=bob@example.com") != std::string::npos);
    QVERIFY(!containsAnyKey(sum));
    // A rate limit is retried by the budget loop on the same account, never on another one.
    AccountPool pool2;
    pool2.setAccounts(threeAccounts());
    pool2.selectIndex(0);
    KeyedProvider limited(pool2);
    limited.failures[kKeyA] = makeFailure(FailureKind::RateLimited, "claude.rate_limit_error", "HTTP 429", 429, 1000);
    BudgetLimits lim;
    lim.maxRateLimitRetries = 2;
    BudgetedProvider budget2(limited, lim, PriceTable{}, {}, &clock);
    budget2.setAccountLabel([&pool2] { return pool2.activeEmail(); });
    AccountFailoverProvider p2(budget2, pool2);
    QVERIFY(!p2.send(request()).ok);
    QCOMPARE(int(limited.usedKeys.size()), 3);  // first try + 2 retries
    for (const auto& k : limited.usedKeys) QCOMPARE(k, kKeyA);
    QCOMPARE(budget2.ledger().perAccount().at("alice@example.com").attempts, 3);
    QCOMPARE(int(budget2.ledger().perAccount().size()), 1);
}

// MG-1356 FR-004: a send that moves on to the next account reports the time of every key lookup, not only of the last one.
void TestKeyAccounts::failoverAddsEveryKeyLookup() {
    AccountPool pool;
    pool.setAccounts(threeAccounts());
    pool.selectIndex(0);
    KeyedProvider inner(pool);
    inner.lookupMs = {{kKeyA, 7}, {kKeyB, 11}, {kKeyC, 100}};
    inner.failures[kKeyA] = makeFailure(FailureKind::Authentication, "claude.authentication_error", "HTTP 401", 401);
    AccountFailoverProvider p(inner, pool);
    const auto moved = p.send(request());
    QVERIFY(moved.ok);
    QCOMPARE(int(inner.usedKeys.size()), 2);
    QCOMPARE(moved.credentialReadMs, std::int64_t(18));
    const auto next = p.send(request());  // a new request starts from nothing
    QVERIFY(next.ok);
    QCOMPARE(next.credentialReadMs, std::int64_t(11));
    // Every account refused: the failure carries the time too, else it would count as the provider's.
    inner.failures[kKeyB] = makeFailure(FailureKind::Permission, "claude.permission_error", "HTTP 403", 403);
    inner.failures[kKeyC] = makeFailure(FailureKind::Authentication, "claude.authentication_error", "HTTP 401", 401);
    const auto refused = p.send(request());
    QVERIFY(!refused.ok);
    QCOMPARE(refused.credentialReadMs, std::int64_t(111));
}

MG_QTEST_APPLESS_MAIN(test_key_accounts, TestKeyAccounts)
#include "test_key_accounts.moc"
