// MG-1368 (CAP-0082, US2) Qt-free check: with prompt caching on, every Claude call of a tool conversation records its
// cache settings (prefix, kind "ephemeral", the marked places system, tools and turn:0); with caching off no record has
// the field and the request hash is unchanged; a local-kind call records nothing; an audit without the field reads and
// writes back byte-identical. Scripted providers only (labelled mock): no network, no provider call, no spend.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/cache_marks.h"
#include "midigenesis/ai/toolloop.h"

using namespace mg;
using namespace mg::ai;

namespace {
int g_fail = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++g_fail;
    }
}

// Answers with a tool call on the first two calls and ends the turn on the third.
class Scripted : public ModelProvider {
public:
    explicit Scripted(ProviderCapabilities caps) : caps_(std::move(caps)) {}
    std::string name() const override { return "scripted"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return caps_; }
    StructuredResponse send(const StructuredRequest& r) override {
        ++calls_;
        StructuredResponse out;
        out.ok = true;
        out.model = r.model;
        out.usage.reported = true;
        if (calls_ < 3) {
            out.stopReason = StopReason::ToolUse;
            out.toolCalls.push_back({"toolu_" + std::to_string(calls_), "song_summary", Json(JsonObject{})});
        } else {
            out.stopReason = StopReason::EndTurn;
            out.text = "done";
        }
        return out;
    }

private:
    ProviderCapabilities caps_;
    int calls_ = 0;
};

StructuredRequest request(bool cache) {
    StructuredRequest r;
    r.content = SongContent::noSong();
    r.model = "claude-test-model";
    r.system = "You are the arranger.";
    r.turns = {{"user", "Song context and the request.", {}, {}}};
    r.maxTokens = 256;
    r.cachePrefix = cache;
    return r;
}

std::vector<ClientTool> tools() {
    ClientTool t;
    t.definition = {"song_summary", "Summary of the song", Json(JsonObject{{"type", Json("object")}}), false};  // not strict: the record is under test
    t.handler = [](const Json&) { return ToolOutcome{true, "4 bars"}; };
    return {t};
}

SessionAudit run(bool cache, ProviderCapabilities caps, bool songContext = true) {
    Scripted inner(std::move(caps));
    SessionAudit audit;
    RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
    ToolLoopOptions options;
    if (songContext) options.cacheSongContext = true;  // else the options every product caller uses today
    const auto res = runToolLoop(rec, request(cache), tools(), options);
    check(res.ok, "the scripted tool conversation ends");
    check(res.providerCalls == 3, "three calls");
    return audit;
}
}  // namespace

// The records that do not name exactly the cache settings and the places given.
std::vector<std::string> wrongRecords(const SessionAudit& a, const std::vector<std::string>& places) {
    std::vector<std::string> out;
    for (const auto& r : a.records) {
        const std::string at = "record " + std::to_string(r.seq);
        if (!r.cache) {
            out.push_back(at + " has no cache settings");
            continue;
        }
        const Json& c = *r.cache;
        std::vector<std::string> marked;
        for (const auto& m : c["marked"].asArray()) marked.push_back(m.asString());
        if (!c["prefix"].asBool(false) || c["kind"].asString() != "ephemeral" || marked != places) out.push_back(at + " says " + c.dump());
    }
    return out;
}

MG_TEST_MAIN(mg1368_cache_record_check) {
    // SC-002: 3 of 3 records with caching on name the marked places.
    const SessionAudit on = run(true, claudeCapabilities());
    check(on.records.size() == 3, "three records with caching on");
    for (const auto& w : wrongRecords(on, {"system", "tools", "turn:0"})) check(false, w);
    // PF-2 (plant): a record without its settings, and one that names another place, are both caught.
    {
        SessionAudit planted = on;
        if (planted.records.size() == 3) {
            planted.records[1].cache.reset();
            (*planted.records[2].cache)["marked"] = Json(JsonArray{Json("system"), Json("tools"), Json("turn:4")});
        }
        const auto caught = wrongRecords(planted, {"system", "tools", "turn:0"});
        check(caught.size() == 2 && caught.front() == "record " + std::to_string(planted.records[1].seq) + " has no cache settings",
              "PF-2: the planted records are caught");
    }
    // As the product runs it: instructions and tools are marked, the song context is not (the privacy text says so).
    const SessionAudit product = run(true, claudeCapabilities(), false);
    check(product.records.size() == 3, "three records with the product's options");
    for (const auto& w : wrongRecords(product, {"system", "tools"})) check(false, "product options: " + w);
    // The record is written and read back unchanged.
    const Json onJson = auditToJson(on);
    auto back = auditFromJson(onJson);
    check(back.ok() && auditToJson(back.value()) == onJson, "caching-on audit round trip identical");
    check(!onJson["records"].asArray().empty() && onJson["records"].asArray()[0].contains("cache"), "cache written to JSON");

    // 0 records with caching off carry the field; the request hash ignores the declared turn when caching is off.
    const SessionAudit off = run(false, claudeCapabilities());
    for (const auto& r : off.records) check(!r.cache.has_value(), "no cache with caching off, record " + std::to_string(r.seq));
    const Json offJson = auditToJson(off);
    for (const auto& r : offJson["records"].asArray()) check(!r.contains("cache"), "no cache key in JSON with caching off");
    auto offBack = auditFromJson(offJson);
    check(offBack.ok() && auditToJson(offBack.value()).dump() == offJson.dump(), "audit without the field round-trips byte-identical");
    StructuredRequest a = request(false), b = request(false);
    b.stableContextTurn = 0;
    check(requestHash(a) == requestHash(b) && requestHash(a, 2) == requestHash(b, 2), "caching off: declared turn not hashed");
    StructuredRequest c = request(true), d = request(true);
    d.stableContextTurn = 0;
    check(requestHash(c) != requestHash(d), "caching on: declared turn hashed");

    // The local route sends no marker, so it records no cache field.
    ProviderCapabilities lc = localCompatibleCapabilities(false);
    lc.toolUse = true;
    const SessionAudit local = run(true, lc);
    for (const auto& r : local.records) check(!r.cache.has_value(), "no cache on a local-kind call");

    // The helper: empty with caching off; turn:<n> only inside the turns.
    StructuredRequest e = request(true);
    e.stableContextTurn = 5;
    check(cacheBreakpoints(e) == std::vector<std::string>{"system"}, "out-of-range turn is not marked");
    check(cacheBreakpoints(request(false)).empty(), "nothing marked with caching off");

    if (g_fail) {
        std::printf("mg1368_cache_record_check: %d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("mg1368_cache_record_check: OK\n");
    return 0;
}
