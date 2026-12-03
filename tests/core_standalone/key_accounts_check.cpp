// Qt-free key-file amendment check (MG-169/MG-172, owner decision 2026-11-30): links only mg_core and runs in the
// core-only preset. Parser (both forms, comments, malformed blocks without key echo), precedence, failover on an
// unusable key and no account switch on a usage limit. Scripted providers and fake keys only.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/privacy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ai;

namespace {
const std::string kA = "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-CA11";
const std::string kB = "sk-ant-api03-FAKEFAKEFAKE-bbbbbbbbbbbbbbbbbbbb-CB22";

class Keyed : public ModelProvider {
public:
    Keyed(AccountPool& p, FailureKind failA, int status) : pool_(p), failA_(failA), status_(status) {}
    int calls = 0;
    std::string name() const override { return "keyed"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest&) override {
        ++calls;
        StructuredResponse r;
        if (pool_.activeKey().value_or("") == kA) {
            r.failure = makeFailure(failA_, "check", "HTTP " + std::to_string(status_), status_, 2000);
            return r;
        }
        r.ok = true;
        return r;
    }

private:
    AccountPool& pool_;
    FailureKind failA_;
    int status_;
};

StructuredRequest request() {
    StructuredRequest r;
    r.turns = {{"user", "hello"}};
    return r;
}
}  // namespace

MG_TEST_MAIN(key_accounts_check) {
    const std::string text = "\xEF\xBB\xBF# fake fixture\r\nalice@example.com\r\n" + kA + "\r\n\r\nbob@example.com," + kB + "\r\nbroken@example.com\r\nsk-ant-FAKE\r\n\r\n";
    const auto p = parseKeyFile(text);
    CHECK(p.accounts.size() == 2);
    CHECK(p.accounts[1].email == "bob@example.com" && p.accounts[1].key == kB);
    CHECK(p.issues.size() == 1 && p.issues[0].code == "keyfile.invalid_key" && p.issues[0].line == 7);
    CHECK(describeIssues(p.issues).find("FAKE") == std::string::npos);
    CHECK(maskApiKey(kA) == "sk-ant-\xE2\x80\xA6" "CA11");
    CHECK(redactText("k=" + kB, PrivacyPolicy{}).find(kB) == std::string::npos);

    CHECK(resolveKeySelection(p.accounts, "", true).source == KeySource::KeyFileFirst);
    CHECK(resolveKeySelection(p.accounts, "bob@example.com", true).index == 1);
    CHECK(resolveKeySelection({}, "", true).source == KeySource::CredentialManager);

    {  // 401: automatic move to the next account, with a notice naming both e-mails
        AccountPool pool;
        pool.setAccounts(p.accounts);
        pool.selectIndex(0);
        Keyed inner(pool, FailureKind::Authentication, 401);
        AccountFailoverProvider fo(inner, pool);
        CHECK(fo.send(request()).ok);
        CHECK(inner.calls == 2 && pool.activeEmail() == "bob@example.com");
        CHECK(fo.notices().size() == 1 && fo.notices()[0].kind == AccountNoticeKind::Switched);
        CHECK(fo.notices()[0].text.find("alice@example.com") != std::string::npos && fo.notices()[0].text.find("FAKE") == std::string::npos);
    }
    {  // 429: no switch, the notice names the account, the limit and the retry time
        AccountPool pool;
        pool.setAccounts(p.accounts);
        pool.selectIndex(0);
        Keyed inner(pool, FailureKind::RateLimited, 429);
        AccountFailoverProvider fo(inner, pool);
        CHECK(!fo.send(request()).ok);
        CHECK(inner.calls == 1 && pool.activeEmail() == "alice@example.com");
        CHECK(fo.notices().size() == 1 && fo.notices()[0].kind == AccountNoticeKind::LimitReached);
        CHECK(fo.notices()[0].text.find("2 s") != std::string::npos);
    }
    std::printf("key_accounts_check: OK\n");
    return 0;
}
