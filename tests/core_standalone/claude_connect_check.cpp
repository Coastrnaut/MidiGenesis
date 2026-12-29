// MG-587 Qt-free check: one-step Claude connect decisions (model list parsing, newest-Opus selection, typed errors,
// commit order and rollback, key redaction) link and run against mg_core alone, in every preset including the core-only
// one. The models port here is a scripted MOCK: no network, no real key (every key-shaped text contains "fake"), never a
// real connection.
#include "mg_test_main.h"
#include <cstdio>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/claude_connect.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

using namespace mg;
using namespace mg::ai;

const std::string kFakeKey = "sk-ant-api03-fake-connect-check-0000000000";

std::string model(const std::string& id, const std::string& name, const std::string& created, const std::string& line,
                  const std::string& lifecycle = "active", bool withLine = true) {
    std::string s = "{\"type\":\"model\",\"id\":\"" + id + "\",\"display_name\":\"" + name + "\",\"created_at\":\"" + created +
                    "\",\"lifecycle\":\"" + lifecycle + "\",\"max_input_tokens\":200000,\"max_tokens\":64000";
    if (withLine) s += line.empty() ? ",\"line\":null" : ",\"line\":\"" + line + "\"";
    return s + "}";
}
std::string page(const std::vector<std::string>& models, bool hasMore, const std::string& lastId) {
    std::string s = "{\"data\":[";
    for (std::size_t i = 0; i < models.size(); ++i) s += (i ? "," : "") + models[i];
    s += "],\"has_more\":" + std::string(hasMore ? "true" : "false");
    s += lastId.empty() ? ",\"last_id\":null}" : ",\"last_id\":\"" + lastId + "\"}";
    return s;
}

struct MockModels : ClaudeModelsPort {  // scripted MOCK transport
    std::deque<ModelsPageResponse> script;
    std::vector<std::string> afterIds;
    std::vector<std::string> keysSeen;
    std::function<void()> onFetch;
    ModelsPageResponse fetchPage(const std::string& key, const std::string& afterId, const std::atomic<bool>&) override {
        afterIds.push_back(afterId);
        if (onFetch) onFetch();
        keysSeen.push_back(key);
        if (script.empty()) return {makeFailure(FailureKind::Network, "mock.empty", "no scripted reply"), {}};
        auto r = script.front();
        script.pop_front();
        return r;
    }
    bool isMock() const override { return true; }
};
ModelsPageResponse okBody(std::string body) { return {ProviderFailure{}, std::move(body)}; }

struct RecordingCommit : ClaudeConnectCommitPort {
    std::vector<std::string> calls;
    std::string failAt;
    std::string failCode = "store.failed", failText = "simulated write failure";
    int yeses = 0;  // MG-5303
    Status look = okStatus();
    void noteYes() override { ++yeses; }
    Status yesStands(const ListedClaudeModel&) override { return look; }
    Status step(const std::string& name) {
        calls.push_back(name);
        if (name == failAt) return Status::fail(failCode, failText);
        return okStatus();
    }
    Status storeKey(const std::string&) override { return step("key"); }
    Status recordConsent(const ListedClaudeModel& m) override { return step("consent:" + m.id); }
    Status applyProfile(const ListedClaudeModel& m) override { return step("profile:" + m.id); }
    mg::Status rollback() override {
        calls.push_back("rollback");
        return mg::okStatus();
    }
};

const std::string kTwoOpusPage1 = page({model("claude-sonnet-x", "Claude Sonnet X", "2026-10-01T00:00:00Z", "sonnet"),
                                        model("claude-opus-old", "Claude Opus Old", "2026-03-01T00:00:00Z", "opus")},
                                       true, "claude-opus-old");
const std::string kTwoOpusPage2 = page({model("claude-opus-new", "Claude Opus New", "2026-09-21T00:00:00Z", "opus"),
                                        model("claude-haiku-y", "Claude Haiku Y", "2026-08-01T00:00:00Z", "haiku")},
                                       false, "claude-haiku-y");
}  // namespace

MG_TEST_MAIN(claude_connect_check) {
    // Key shape and redaction.
    check(validateKeyShape("  " + kFakeKey + "\n").ok() && validateKeyShape("  " + kFakeKey + "\n").value() == kFakeKey, "key trimmed");
    check(!validateKeyShape("").ok() && validateKeyShape("").error().code == "connect.key_format", "empty key");
    check(!validateKeyShape("short-fake").ok(), "short key");
    check(!validateKeyShape("sk-ant-fake with space 000000000").ok(), "space in key");
    {
        auto e = validateKeyShape("sk-ant-fake\x01" "000000000000000000");
        check(!e.ok() && e.error().message.find("fake") == std::string::npos, "error never echoes the key");
    }
    check(redactKey("bad key " + kFakeKey + " here", kFakeKey).find(kFakeKey) == std::string::npos, "redact exact key");
    check(redactKey("Bearer sk-ant-other-fake-111111111111", "").find("sk-ant-other") == std::string::npos, "redact key-like token");

    // RFC 3339.
    check(parseRfc3339("1970-01-01T00:00:00Z") == 0, "epoch");
    check(parseRfc3339("2026-09-21T00:00:00Z") > parseRfc3339("2026-03-01T00:00:00Z"), "ordering");
    check(parseRfc3339("2026-09-21T02:00:00+02:00") == parseRfc3339("2026-09-21T00:00:00Z"), "offset");
    check(parseRfc3339("2019-12-27T18:11:19.117Z") > 0, "fraction");
    check(parseRfc3339("not a date") == 0, "unparsable");

    // Parsing.
    {
        auto p = parseModelsPage(kTwoOpusPage1, 0);
        check(p.ok() && p.value().models.size() == 2 && p.value().hasMore && p.value().lastId == "claude-opus-old", "page parsed");
        if (p.ok()) {
            check(p.value().models[1].lineKnown && p.value().models[1].line == "opus" && p.value().models[1].listIndex == 1, "fields");
            check(p.value().models[0].maxInputTokens == 200000 && p.value().models[0].maxTokens == 64000, "limits");
        }
        check(!parseModelsPage("[]", 0).ok() && parseModelsPage("[]", 0).error().code == "connect.malformed", "not an object");
        check(!parseModelsPage("{\"data\":[],\"has_more\":true,\"last_id\":null}", 0).ok(), "has_more without last_id");
        auto skip = parseModelsPage(page({"{\"id\":\"\"}", model("ok-model", "Ok", "2026-01-01T00:00:00Z", "")}, false, ""), 5);
        check(skip.ok() && skip.value().models.size() == 1 && skip.value().models[0].listIndex == 5, "unusable id skipped");
        check(skip.ok() && skip.value().models[0].lineKnown && skip.value().models[0].line.empty(), "null line");
    }
    check(modelsPageQuery("") == "limit=1000", "query first page");
    check(modelsPageQuery("claude-opus old&x") == "limit=1000&after_id=claude-opus%20old%26x", "query encoded");

    // Selection.
    {
        auto p1 = parseModelsPage(kTwoOpusPage1, 0).value();
        auto p2 = parseModelsPage(kTwoOpusPage2, 2).value();
        auto all = p1.models;
        all.insert(all.end(), p2.models.begin(), p2.models.end());
        auto s = selectNewestOpus(all);
        check(s.found && s.isOpus && s.model.id == "claude-opus-new", "newest opus by created_at, across pages");
        // Ties and epoch dates: the provider's order (lower listIndex) wins.
        auto tie = parseModelsPage(page({model("opus-a", "Claude Opus A", "1970-01-01T00:00:00Z", "opus"),
                                         model("opus-b", "Claude Opus B", "1970-01-01T00:00:00Z", "opus")}, false, ""), 0).value();
        check(selectNewestOpus(tie.models).model.id == "opus-a", "tie by list order");
        // Deprecated loses to active; retired never chosen.
        auto life = parseModelsPage(page({model("opus-dep", "Claude Opus D", "2026-11-01T00:00:00Z", "opus", "deprecated"),
                                          model("opus-ret", "Claude Opus R", "2026-12-01T00:00:00Z", "opus", "retired"),
                                          model("opus-act", "Claude Opus A", "2026-01-01T00:00:00Z", "opus")}, false, ""), 0).value();
        check(selectNewestOpus(life.models).model.id == "opus-act", "active before deprecated, retired excluded");
        // A null line is never Opus even if the id says so; a missing line key falls back to the display name.
        auto nul = parseModelsPage(page({model("claude-opus-like", "Claude Opus Like", "2026-01-01T00:00:00Z", "")}, false, ""), 0).value();
        check(!selectNewestOpus(nul.models).found, "null line not opus");
        auto old = parseModelsPage(page({model("legacy", "Claude Opus Legacy", "2025-01-01T00:00:00Z", "", "active", false)}, false, ""), 0).value();
        check(selectNewestOpus(old.models).found, "missing line falls back to display name");
        // Best available without Opus.
        auto noOpus = parseModelsPage(page({model("haiku-new", "Claude Haiku N", "2026-11-01T00:00:00Z", "haiku"),
                                            model("sonnet-old", "Claude Sonnet O", "2026-02-01T00:00:00Z", "sonnet")}, false, ""), 0).value();
        auto b = selectBestAvailable(noOpus.models);
        check(b.found && !b.isOpus && b.model.id == "sonnet-old", "best available: line rank first");
        check(!selectBestAvailable({}).found, "empty list");
    }

    // Error mapping.
    check(classifyModelsFailure(makeFailure(FailureKind::Authentication, "http.401", "x", 401)) == ConnectErrorKind::InvalidKey, "401");
    check(classifyModelsFailure(makeFailure(FailureKind::Permission, "http.403", "x", 403)) == ConnectErrorKind::NoAccess, "403");
    check(classifyModelsFailure(makeFailure(FailureKind::RateLimited, "http.429", "x", 429)) == ConnectErrorKind::RateLimited, "429");
    check(classifyModelsFailure(makeFailure(FailureKind::Overloaded, "http.529", "x", 529)) == ConnectErrorKind::RateLimited, "529");
    check(classifyModelsFailure(makeFailure(FailureKind::Network, "net", "x")) == ConnectErrorKind::Network, "network");
    check(classifyModelsFailure(makeFailure(FailureKind::Timeout, "t", "x")) == ConnectErrorKind::Network, "timeout");
    check(classifyModelsFailure(makeFailure(FailureKind::PolicyRefused, "p", "x")) == ConnectErrorKind::Network, "policy");
    check(classifyModelsFailure(makeFailure(FailureKind::ServerError, "http.500", "x", 500)) == ConnectErrorKind::ProviderError, "500");
    check(classifyModelsFailure(makeFailure(FailureKind::Cancelled, "c", "x")) == ConnectErrorKind::Cancelled, "cancel");
    check(classifyModelsFailure(makeFailure(FailureKind::MalformedResponse, "m", "x")) == ConnectErrorKind::Malformed, "malformed");
    for (auto k : {ConnectErrorKind::KeyFormat, ConnectErrorKind::ConsentMissing, ConnectErrorKind::InvalidKey, ConnectErrorKind::NoAccess,
                   ConnectErrorKind::Network, ConnectErrorKind::RateLimited, ConnectErrorKind::ProviderError, ConnectErrorKind::Malformed,
                   ConnectErrorKind::NoOpus, ConnectErrorKind::NoModels, ConnectErrorKind::StoreFailed, ConnectErrorKind::Cancelled})
        check(!connectErrorMessage(k).empty() && makeConnectError(k).code == "connect." + connectErrorName(k), "every kind has text and code");

    std::atomic<bool> noCancel{false};
    // Success over two pages: commit order key -> consent -> profile.
    {
        MockModels m;
        m.script = {okBody(kTwoOpusPage1), okBody(kTwoOpusPage2)};
        RecordingCommit c;
        ClaudeConnector conn(m, c);
        auto r = conn.connect("  " + kFakeKey + " ", true, noCancel);
        check(r.connected && r.isOpus && r.model.id == "claude-opus-new", "connected newest opus");
        check(r.statusText == "Connected: Claude Opus New", "status text");
        check(r.mockTransport, "mock labelled");
        check(m.afterIds.size() == 2 && m.afterIds[0].empty() && m.afterIds[1] == "claude-opus-old", "pagination with after_id");
        check(m.keysSeen.size() == 2 && m.keysSeen[0] == kFakeKey, "trimmed key passed to port only");
        check((c.calls == std::vector<std::string>{"key", "consent:claude-opus-new", "profile:claude-opus-new"}), "commit order");
    }
    // Refusals before any request.
    {
        MockModels m;
        RecordingCommit c;
        ClaudeConnector conn(m, c);
        auto bad = conn.connect("fake", true, noCancel);
        check(!bad.connected && bad.error.kind == ConnectErrorKind::KeyFormat && m.afterIds.empty() && c.calls.empty(), "key format: nothing sent");
        auto noConsent = conn.connect(kFakeKey, false, noCancel);
        check(noConsent.error.kind == ConnectErrorKind::ConsentMissing && m.afterIds.empty(), "consent missing: nothing sent");
        std::atomic<bool> cancelled{true};
        auto can = conn.connect(kFakeKey, true, cancelled);
        check(can.error.kind == ConnectErrorKind::Cancelled && m.afterIds.empty() && c.calls.empty(), "cancel before start");
    }
    // Typed failures store nothing and never echo the key.
    struct Case { FailureKind kind; int status; ConnectErrorKind expect; };
    for (const auto& cs : {Case{FailureKind::Authentication, 401, ConnectErrorKind::InvalidKey}, Case{FailureKind::Permission, 403, ConnectErrorKind::NoAccess},
                           Case{FailureKind::RateLimited, 429, ConnectErrorKind::RateLimited}, Case{FailureKind::Network, 0, ConnectErrorKind::Network},
                           Case{FailureKind::ServerError, 500, ConnectErrorKind::ProviderError}}) {
        MockModels m;
        m.script = {{makeFailure(cs.kind, "http." + std::to_string(cs.status), "server said: " + kFakeKey, cs.status), {}}};
        RecordingCommit c;
        ClaudeConnector conn(m, c);
        auto r = conn.connect(kFakeKey, true, noCancel);
        check(!r.connected && r.error.kind == cs.expect, "typed failure kind");
        check(c.calls.empty(), "failure stores nothing");
        check(r.error.message.find(kFakeKey) == std::string::npos && r.statusText.find(kFakeKey) == std::string::npos, "failure redacted");
        check(r.error.httpStatus == cs.status, "status kept");
    }
    // Malformed page, endless pagination, empty list.
    {
        MockModels m;
        m.script = {okBody("{\"oops\":1}")};
        RecordingCommit c;
        ClaudeConnector conn(m, c);
        check(conn.connect(kFakeKey, true, noCancel).error.kind == ConnectErrorKind::Malformed, "malformed page");
    }
    {
        MockModels m;
        for (int i = 0; i < kMaxModelsPages + 2; ++i)
            m.script.push_back(okBody(page({model("m" + std::to_string(i), "M", "2026-01-01T00:00:00Z", "sonnet")}, true, "m" + std::to_string(i))));
        RecordingCommit c;
        ClaudeConnector conn(m, c);
        auto r = conn.connect(kFakeKey, true, noCancel);
        check(r.error.kind == ConnectErrorKind::Malformed && static_cast<int>(m.afterIds.size()) == kMaxModelsPages, "pagination bound");
    }
    {
        MockModels m;
        m.script = {okBody(page({}, false, ""))};
        RecordingCommit c;
        ClaudeConnector conn(m, c);
        check(conn.connect(kFakeKey, true, noCancel).error.kind == ConnectErrorKind::NoModels, "no models");
    }
    // No Opus: offer, nothing stored until accepted; accepting commits the offered model without another request.
    {
        MockModels m;
        m.script = {okBody(page({model("sonnet-a", "Claude Sonnet A", "2026-05-01T00:00:00Z", "sonnet"),
                                 model("haiku-b", "Claude Haiku B", "2026-06-01T00:00:00Z", "haiku")}, false, ""))};
        RecordingCommit c;
        ClaudeConnector conn(m, c);
        auto v = conn.validate(kFakeKey, true, noCancel);
        check(!v.ok && v.error.kind == ConnectErrorKind::NoOpus && v.selection.found && v.selection.model.id == "sonnet-a", "no opus offer");
        check(v.error.message.find("Claude Sonnet A") != std::string::npos, "offer named");
        auto declined = conn.commit(kFakeKey, v, false);
        check(!declined.connected && c.calls.empty(), "not stored without acceptance");
        auto accepted = conn.commit(kFakeKey, v, true);
        check(accepted.connected && !accepted.isOpus && accepted.model.id == "sonnet-a" && m.afterIds.size() == 1, "offer accepted, no new request");
        check(accepted.statusText.find("not an Opus") != std::string::npos, "status says not Opus");
    }
    // A failing commit step rolls back and reports store_failed.
    for (const char* failAt : {"key", "consent:claude-opus-new", "profile:claude-opus-new"}) {
        MockModels m;
        m.script = {okBody(kTwoOpusPage1), okBody(kTwoOpusPage2)};
        RecordingCommit c;
        c.failAt = failAt;
        ClaudeConnector conn(m, c);
        auto r = conn.connect(kFakeKey, true, noCancel);
        check(!r.connected && r.error.kind == ConnectErrorKind::StoreFailed, "store failed");
        check(!c.calls.empty() && c.calls.back() == "rollback", "rollback after failed step");
    }
    // MG-5303: the yes is noted before the first page is asked, and only with the person's consent. A withdrawal found before the
    // key is stored stops everything; one found with the permission is rolled back. Every other fault keeps its words.
    {
        const auto run = [&](RecordingCommit& c, int& yesesAtFirstPage) {
            MockModels m;
            m.script = {okBody(kTwoOpusPage1), okBody(kTwoOpusPage2)};
            yesesAtFirstPage = -1;
            m.onFetch = [&] {
                if (yesesAtFirstPage < 0) yesesAtFirstPage = c.yeses;
            };
            ClaudeConnector conn(m, c);
            return conn.connect(kFakeKey, true, noCancel);
        };
        const std::string said = "Connecting was cancelled. Nothing was stored. (the consent was withdrawn)";
        int first = 0;
        RecordingCommit good;
        check(run(good, first).connected && first == 1 && good.yeses == 1, "the yes is noted once, before the first page");
        RecordingCommit never;
        MockModels none;
        ClaudeConnector conn(none, never);
        check(conn.connect(kFakeKey, false, noCancel).error.kind == ConnectErrorKind::ConsentMissing && never.yeses == 0, "without consent there is no yes");
        RecordingCommit early;
        early.look = Status::fail("connect.consent_withdrawn", "the consent was withdrawn");
        auto r = run(early, first);
        check(!r.connected && r.error.kind == ConnectErrorKind::Cancelled && r.statusText == said && early.calls.empty(), ("withdrawn before the key: " + r.statusText).c_str());
        RecordingCommit late;
        late.failAt = "consent:claude-opus-new";
        late.failCode = "connect.consent_withdrawn";
        late.failText = "the consent was withdrawn";
        r = run(late, first);
        check(!r.connected && r.error.kind == ConnectErrorKind::Cancelled && r.statusText == said && late.calls.back() == "rollback", ("withdrawn at the permission: " + r.statusText).c_str());
        RecordingCommit doubt;
        doubt.look = Status::fail("ws.consent.withdrawals_unreadable", "simulated");
        r = run(doubt, first);
        check(!r.connected && r.error.kind == ConnectErrorKind::StoreFailed && doubt.calls.empty() && r.statusText.find("(ws.consent.withdrawals_unreadable: simulated)") != std::string::npos,
              ("in doubt: " + r.statusText).c_str());
    }
    // A commit of a failed outcome does nothing.
    {
        MockModels m;
        RecordingCommit c;
        ClaudeConnector conn(m, c);
        ValidationOutcome v;
        v.error = makeConnectError(ConnectErrorKind::InvalidKey);
        check(!conn.commit(kFakeKey, v).connected && c.calls.empty(), "failed outcome not committed");
    }

    // Fix 2026-12-03 (paper item 3): a pinned model replaces the newest-Opus default; the default is unchanged.
    {
        auto pinnedRun = [&](const std::string& pin, MockModels& m, RecordingCommit& c, ConnectResult* res) {
            m.script = {okBody(kTwoOpusPage1), okBody(kTwoOpusPage2)};
            ClaudeConnector conn(m, c);
            conn.setPinnedModel(pin);
            std::atomic<bool> cancel{false};
            auto v = conn.validate(kFakeKey, true, cancel);
            if (res) *res = conn.commit(kFakeKey, v);
            return v;
        };
        {
            MockModels m;
            RecordingCommit c;
            ConnectResult r;
            auto v = pinnedRun("claude-opus-old", m, c, &r);
            check(v.ok && v.selection.found && v.selection.pinned && v.selection.model.id == "claude-opus-old", "pinned model selected");
            check(v.selection.reason.find("pinned") != std::string::npos, "pinned reason");
            check(r.connected && r.pinned && r.model.id == "claude-opus-old", "pinned model committed");
            check(c.calls.size() == 3 && c.calls[2] == "profile:claude-opus-old", "pinned profile applied");
            check(r.statusText.find("pinned") != std::string::npos, "status names the pin");
        }
        {
            MockModels m;
            RecordingCommit c;
            auto v = pinnedRun("  claude-sonnet-x ", m, c, nullptr);
            check(v.ok && v.selection.pinned && !v.selection.isOpus && v.selection.model.id == "claude-sonnet-x",
                  "a pinned non-Opus model is the person's choice (no NoOpus offer), trimmed");
        }
        {
            MockModels m;
            RecordingCommit c;
            ConnectResult r;
            auto v = pinnedRun("claude-opus-missing", m, c, &r);
            check(!v.ok && v.error.kind == ConnectErrorKind::PinnedUnavailable && v.error.code == "connect.pinned_unavailable",
                  "unlisted pin refused");
            check(!v.selection.found && v.error.message.find("claude-opus-missing") != std::string::npos, "no silent fallback; pin named");
            check(!r.connected && c.calls.empty(), "nothing committed for an unavailable pin");
        }
        {
            MockModels m;
            m.script = {okBody(page({model("opus-ret", "Claude Opus R", "2026-12-01T00:00:00Z", "opus", "retired"),
                                     model("opus-act", "Claude Opus A", "2026-01-01T00:00:00Z", "opus")}, false, ""))};
            RecordingCommit c;
            ClaudeConnector conn(m, c);
            conn.setPinnedModel("opus-ret");
            std::atomic<bool> cancel{false};
            auto v = conn.validate(kFakeKey, true, cancel);
            check(!v.ok && v.error.kind == ConnectErrorKind::PinnedUnavailable, "retired pin refused");
        }
        {
            MockModels m;
            RecordingCommit c;
            auto v = pinnedRun("", m, c, nullptr);
            check(v.ok && !v.selection.pinned && v.selection.model.id == "claude-opus-new", "no pin: newest Opus as before");
        }
        check(connectErrorName(ConnectErrorKind::PinnedUnavailable) == "pinned_unavailable", "pinned error name");
        auto all = parseModelsPage(kTwoOpusPage1, 0).value().models;
        check(selectPinnedModel(all, "claude-sonnet-x").found && !selectPinnedModel(all, "nope").found, "selectPinnedModel");
    }

    if (failures == 0) std::printf("claude_connect_check: OK\n");
    return failures == 0 ? 0 : 1;
}
