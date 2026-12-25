// MG-3656: the factory arm, the pool, the cell request and the scripted mock route (see midigenesis/ai/factory.h).
#include <algorithm>
#include <chrono>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <thread>

#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::ai::factory {

namespace {

Result<std::string> readFile(const std::filesystem::path& p) {
    auto r = platform::readLimited(p, std::size_t{64} << 20);
    if (!r.ok()) return Result<std::string>::fail(r.error().code, r.error().message + " (" + pathToUtf8(p.filename()) + ")");
    return r.value();
}

template <class T>
Result<T> bad(const char* code, const std::string& m) { return Result<T>::fail(code, m); }

bool allowedKeys(const Json& j, std::initializer_list<const char*> keys, std::string& unknown) {
    std::set<std::string> ok;
    for (auto* k : keys) ok.insert(k);
    for (const auto& [k, v] : j.asObject())
        if (!ok.count(k)) { unknown = k; return false; }
    return true;
}

}  // namespace

Result<Arm> parseArm(const Json& j, const std::filesystem::path& baseDir) {
    auto fail = [](const std::string& m) { return bad<Arm>("factory.arm", m); };
    if (!j.isObject() || j["schema"].asString() != kArmSchema) return fail(std::string("expected schema ") + kArmSchema);
    std::string unknown;
    if (!allowedKeys(j, {"schema", "route", "sheet", "model", "effort", "max_tokens", "pause_limit", "cli_version", "mock", "wall_limit_s", "sheet_sha256",
                         "sent_briefs", "sent_briefs_sha256", "allow_continuation", "join_checks", "usage_points_per_song"}, unknown))
        return fail("unknown field " + unknown);
    Arm a;
    a.route = j["route"].asString();
    if (a.route != "cli" && a.route != "api" && a.route != "mock") return fail("route is cli, api or mock");
    if (j.contains("sheet")) a.sheet = j["sheet"].asString();
    // MG-3654 amendment 006: create-v1, or any mg.factory.sheet/1 sheet pinned by its sha256 (checked by the host).
    a.sheetSha256 = j["sheet_sha256"].asString();
    if (a.sheet == kSheetCreateV1) {
        if (j.contains("sheet_sha256")) return fail("create-v1 is built in; sheet_sha256 pins another sheet only");
    } else {
        const bool hex = a.sheetSha256.size() == 64 && std::all_of(a.sheetSha256.begin(), a.sheetSha256.end(), [](char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        });
        if (a.sheet.empty() || a.sheet.size() > 260) return fail("sheet is create-v1, a sheet name id@version or a sheet file");
        if (!hex) return fail("sheet " + a.sheet + " needs sheet_sha256, its 64 lower-case hex sheet hash (a sheet is always pinned)");
    }
    a.model = j["model"].asString();
    if (a.model.empty()) return fail("model is required");
    a.effort = j["effort"].asString();
    if (!(a.effort.empty() || a.effort == "low" || a.effort == "medium" || a.effort == "high" || a.effort == "xhigh" ||
          a.effort == "max"))
        return fail("effort is low, medium, high, xhigh or max");
    if (j.contains("max_tokens")) {
        if (!j["max_tokens"].isInt() || j["max_tokens"].asInt() < 1 || j["max_tokens"].asInt() > 128000)
            return fail("max_tokens is 1..128000");
        a.maxTokens = static_cast<int>(j["max_tokens"].asInt());
    }
    if (j.contains("pause_limit")) {
        if (!j["pause_limit"].isNumber() || j["pause_limit"].asDouble() < 1 || j["pause_limit"].asDouble() > 95)
            return fail("pause_limit is 1..95");
        a.pauseLimit = j["pause_limit"].asDouble();
    }
    if (j.contains("usage_points_per_song")) {  // MG-4573: the planned use of one song, before the run folder has its own
        if (!j["usage_points_per_song"].isNumber() || !(j["usage_points_per_song"].asDouble() >= 0.1) || j["usage_points_per_song"].asDouble() > 100)
            return fail("usage_points_per_song is a number 0.1..100 (the usage points one song takes); leave it out for no planned estimate");
        a.usagePointsPerSong = j["usage_points_per_song"].asDouble();
    }
    if (j.contains("wall_limit_s")) {  // MG-3668
        if (!j["wall_limit_s"].isInt() || j["wall_limit_s"].asInt() < 60 || j["wall_limit_s"].asInt() > 14400)
            return fail("wall_limit_s is 60..14400 seconds");
        a.wallLimitS = static_cast<int>(j["wall_limit_s"].asInt());
    }
    a.cliVersion = j["cli_version"].asString();
    if (a.route == "cli" && a.cliVersion.empty()) return fail("a cli arm names its cli_version");
    if (j.contains("allow_continuation")) {  // MG-3912: one way to say yes, so a plan never has two hashes
        if (a.route != "cli" || !j["allow_continuation"].asBool(false))
            return fail("allow_continuation is true and only for a cli arm; leave it out to hold a continued song");
        a.allowContinuation = true;
    }
    if (j.contains("join_checks")) {  // MG-4251: one written form for one meaning, as above
        const std::string rule = "join_checks is a list of the checks that hold a joined song, each once and in this order: part_length, unplaced_part, "
                                 "drum_rows, empty_bar, line_twice; leave it out when no check holds";
        if (!a.allowContinuation) return fail("join_checks needs \"allow_continuation\": true: without it no song is joined from continued replies");
        if (!j["join_checks"].isArray() || j["join_checks"].asArray().empty()) return fail(rule);
        std::size_t from = 0;
        for (const auto& name : j["join_checks"].asArray()) {
            while (from < std::size(kJoinChecks) && name.asString() != kJoinChecks[from]) ++from;
            if (from == std::size(kJoinChecks)) return fail(rule + " (\"" + name.asString() + "\" is unknown, comes twice or is out of order)");
            a.joinChecks.push_back(kJoinChecks[from++]);
        }
    }
    Json pinned = j;
    pinned["wall_limit_s"] = Json(a.wallLimitS);  // always in the label (MG-3668)
    // MG-3909: a cli arm naming a Claude Code alias pins it as model_alias, so the plan the person approves and the label
    // say "alias: opus"; a fixed id gains nothing (its pinned arm, label and plan are byte-identical).
    if (a.route == "cli" && (a.model == "opus" || a.model == "sonnet" || a.model == "haiku")) {
        a.modelAlias = a.model;
        pinned["model_alias"] = Json(a.modelAlias);
    }
    if (a.route == "mock") {
        a.mockPath = j["mock"].asString();
        if (a.mockPath.empty()) return fail("a mock arm names its mock script");
        auto text = readFile(baseDir / pathFromUtf8(a.mockPath));
        if (!text.ok()) return Result<Arm>(text.error());
        a.mockSha256 = sha256Hex(text.value());
        pinned["mock"] = Json(a.mockSha256);
    } else if (j.contains("mock")) {
        return fail("mock is only for a mock arm");
    }
    // MG-3654 amendment 007: a sent-brief carrier, pinned by its sha256 (the label pins the hash, not the path).
    if (j.contains("sent_briefs") || j.contains("sent_briefs_sha256")) {
        if (!j["sent_briefs"].isString() || j["sent_briefs"].asString().empty() || !j["sent_briefs_sha256"].isString())
            return fail("sent_briefs and sent_briefs_sha256 come together");
        if (a.sheet == kSheetCreateV1) return fail("sent_briefs needs a pinned sheet (a harness sheet), not create-v1");
        a.sentBriefsPath = j["sent_briefs"].asString();
        a.sentBriefsSha256 = j["sent_briefs_sha256"].asString();
        auto text = readFile(baseDir / pathFromUtf8(a.sentBriefsPath));
        if (!text.ok()) return Result<Arm>(text.error());
        if (sha256Hex(text.value()) != a.sentBriefsSha256)
            return fail("sent_briefs " + a.sentBriefsPath + " has sha256 " + sha256Hex(text.value()) + ", not the pinned " + a.sentBriefsSha256);
        pinned["sent_briefs"] = Json(a.sentBriefsSha256);
    }
    a.json = pinned;
    a.baseDir = baseDir;
    a.label = sha256Hex(pinned.dump());
    return a;
}

std::string continuationWarning(const Arm& arm) {
    if (arm.route != "cli" || arm.effort != "max" || arm.allowContinuation) return {};
    return "effort max without \"allow_continuation\": a song whose first reply reaches the output limit is ended there and held "
           "(factory.cli_continued), often without any chart text; to let Claude Code go on, add \"allow_continuation\": true to the "
           "arm file and plan again (each extra reply can cost up to max_tokens again)";
}

Result<Arm> readArm(const std::filesystem::path& file) {
    auto text = readFile(file);
    if (!text.ok()) return Result<Arm>(text.error());
    auto j = Json::parseStrict(text.value());
    if (!j.ok()) return bad<Arm>("factory.arm", "the arm is not JSON: " + j.error().message);
    return parseArm(j.value(), file.parent_path());
}

Result<std::vector<Cell>> parsePool(const Json& j) {
    using R = Result<std::vector<Cell>>;
    auto fail = [](const std::string& m) { return R::fail("factory.pool", m); };
    if (!j.isObject() || j["schema"].asString() != kCellsSchema)
        return R::fail("factory.pool_schema", "unknown pool schema \"" + (j.isObject() ? j["schema"].asString() : std::string()) +
                                                  "\"; the factory reads mg.factory.cells/1 or an MG-3653 mg.factory.pool/1");
    std::string unknown;
    if (!allowedKeys(j, {"schema", "cells", "plan_version"}, unknown)) return fail("unknown field " + unknown);
    if (j.contains("plan_version") && (!j["plan_version"].isInt() || j["plan_version"].asInt() < 1 || j["plan_version"].asInt() > kPlanVersionArgv))
        return fail("plan_version is 1 or 2 (MG-4574: 2 hashes the planned command lines)");
    if (!j["cells"].isArray() || j["cells"].size() == 0 || j["cells"].size() > 9999) return fail("1..9999 cells");
    std::vector<Cell> out;
    std::set<std::int64_t> numbers;
    std::set<std::string> titles;
    for (const auto& c : j["cells"].asArray()) {
        if (!c.isObject() || !allowedKeys(c, {"number", "title", "brief", "seed", "anchor"}, unknown))
            return fail("a cell holds number, title, brief, seed and anchor only");
        Cell cell;
        if (!c["number"].isInt() || c["number"].asInt() < 1 || c["number"].asInt() > 9999) return fail("cell number is 1..9999");
        cell.number = static_cast<int>(c["number"].asInt());
        cell.title = c["title"].asString();
        cell.brief = c["brief"].asString();
        if (c.contains("seed") && !c["seed"].isInt()) return fail("cell " + std::to_string(cell.number) + ": seed is an integer");
        cell.seed = c["seed"].asInt();
        if (c.contains("anchor")) {  // MG-3686: {title, chart_sha256?, midi_sha256?}
            const Json& a = c["anchor"];
            const auto hex = [](const Json& h) {
                const std::string v = h.asString();
                return h.isString() && v.size() == 64 &&
                       std::all_of(v.begin(), v.end(), [](char x) { return (x >= '0' && x <= '9') || (x >= 'a' && x <= 'f'); });
            };
            if (!a.isObject() || !allowedKeys(a, {"title", "chart_sha256", "midi_sha256"}, unknown) || !a["title"].isString() ||
                a["title"].asString().empty() || (a.contains("chart_sha256") && !hex(a["chart_sha256"])) ||
                (a.contains("midi_sha256") && !hex(a["midi_sha256"])))
                return fail("cell " + std::to_string(cell.number) + ": anchor is {title, chart_sha256?, midi_sha256?} (64 lower-case hex)");
            cell.anchor = a;
        }
        if (!numbers.insert(cell.number).second) return fail("duplicate cell number " + std::to_string(cell.number));
        if (cell.title.empty() || !titles.insert(cell.title).second) return fail("empty or duplicate title in cell " + std::to_string(cell.number));
        if (cell.brief.empty() || cell.brief.size() > verbs::kMaxSentenceChars)
            return fail("cell " + std::to_string(cell.number) + ": the brief is 1..4000 characters");
        out.push_back(std::move(cell));
    }
    std::sort(out.begin(), out.end(), [](const Cell& a, const Cell& b) { return a.number < b.number; });
    return out;
}

Result<std::vector<Cell>> readPool(const std::filesystem::path& file, std::string* sha256Out) {
    auto text = readFile(file);
    if (!text.ok()) return Result<std::vector<Cell>>(text.error());
    if (sha256Out) *sha256Out = sha256Hex(text.value());
    auto j = Json::parseStrict(text.value());
    if (!j.ok()) return Result<std::vector<Cell>>::fail("factory.pool", "the pool is not JSON: " + j.error().message);
    return parsePool(j.value());
}

Result<std::string> cellRequestText(const Cell& c) {
    if (!c.request.empty()) return c.request;  // MG-3654 amendment 006: the host assembled it from the pinned sheet
    verbs::VerbInput in;
    in.verb = verbs::Verb::Create;
    in.sentence = c.brief;
    auto p = verbs::buildVerbRequest(in);
    if (!p.ok()) return Result<std::string>(p.error());
    if (!p.value().request)
        return Result<std::string>::fail("factory.pool", "cell " + std::to_string(c.number) + ": the brief needs an answer first: " +
                                                             p.value().question->text);
    return p.value().request->text;
}

// ---- the scripted mock route ----------------------------------------------------------------------------------------
namespace {

struct MockReply {
    std::vector<std::string> turns;  // one or more texts
    std::optional<ProviderFailure> failure;
    int delayMs = 0;
};

Result<MockReply> mockReply(const Json& r) {
    MockReply m;
    if (!r.isObject()) return Result<MockReply>::fail("factory.mock", "a reply is an object");
    if (r.contains("text")) m.turns.push_back(r["text"].asString());
    if (r.contains("turns"))
        for (const auto& t : r["turns"].asArray()) m.turns.push_back(t.asString());
    if (r.contains("failure")) {
        const Json& f = r["failure"];
        static const std::map<std::string, FailureKind> kinds = {
            {"spend_limit", FailureKind::SpendLimit},     {"rate_limited", FailureKind::RateLimited},
            {"authentication", FailureKind::Authentication}, {"timeout", FailureKind::Timeout},
            {"malformed", FailureKind::MalformedResponse}, {"server_error", FailureKind::ServerError},
            {"refusal", FailureKind::Refusal}};
        auto k = kinds.find(f["kind"].asString());
        if (k == kinds.end()) return Result<MockReply>::fail("factory.mock", "unknown failure kind " + f["kind"].asString());
        m.failure = makeFailure(k->second, f["code"].asString("mock." + k->first), f["message"].asString("scripted failure"));
    }
    m.delayMs = static_cast<int>(r["delay_ms"].asInt(0));
    if (m.turns.empty() && !m.failure) return Result<MockReply>::fail("factory.mock", "a reply holds text, turns or failure");
    return m;
}

class MockSender : public RouteSender {
public:
    MockSender(std::map<std::string, MockReply> byText, MockReply fallback, bool hasFallback)
        : byText_(std::move(byText)), fallback_(std::move(fallback)), hasFallback_(hasFallback) {}
    SendOutcome send(const StructuredRequest& req, const std::filesystem::path&) override {
        SendOutcome o;
        o.response.providerName = "factory-mock";
        o.response.isMock = true;
        o.response.model = req.model;
        o.identity = Json(JsonObject{{"route", Json("mock")}, {"mock", Json(true)}});
        const std::string user = req.turns.empty() ? std::string() : req.turns.front().text;
        auto it = byText_.find(sha256Hex(user));
        const MockReply* r = it != byText_.end() ? &it->second : (hasFallback_ ? &fallback_ : nullptr);
        if (!r) {
            o.response.failure = makeFailure(FailureKind::MalformedResponse, "mock.no_reply", "the mock script has no reply for this cell");
            return o;
        }
        if (r->delayMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(r->delayMs));
        if (r->failure) {
            o.response.failure = *r->failure;
            return o;
        }
        o.turns = r->turns;
        o.response.text = r->turns.back();  // as the CLI's result event: the last turn only
        o.response.ok = true;
        o.response.stopReason = StopReason::EndTurn;
        return o;
    }

private:
    std::map<std::string, MockReply> byText_;
    MockReply fallback_;
    bool hasFallback_;
};

class MockRoute : public Route {
public:
    MockRoute(std::map<std::string, MockReply> byText, MockReply fallback, bool hasFallback, std::string sha)
        : byText_(std::move(byText)), fallback_(std::move(fallback)), hasFallback_(hasFallback), sha_(std::move(sha)) {}
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override {
        return Json(JsonObject{{"route", Json("mock")}, {"mock", Json(true)}, {"script_sha256", Json(sha_)}});
    }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<MockSender>(byText_, fallback_, hasFallback_); }

private:
    std::map<std::string, MockReply> byText_;
    MockReply fallback_;
    bool hasFallback_;
    std::string sha_;
};

}  // namespace

// The script keys replies by brief text ("briefs": {brief: reply}) with an optional "default"; the sender finds a reply by
// the request text's hash, so a reply always belongs to the cell whose request it answers.
Result<std::unique_ptr<Route>> makeMockRoute(const Arm& arm) {
    using R = Result<std::unique_ptr<Route>>;
    if (arm.route != "mock") return R::fail("factory.route_unavailable", "not a mock arm");
    auto text = readFile(arm.baseDir / pathFromUtf8(arm.mockPath));
    if (!text.ok()) return R(text.error());
    auto j = Json::parseStrict(text.value());
    if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kMockSchema)
        return R::fail("factory.mock", std::string("expected schema ") + kMockSchema);
    const Json& s = j.value();
    MockReply fallback;
    bool hasFallback = false;
    if (s.contains("default")) {
        auto d = mockReply(s["default"]);
        if (!d.ok()) return R(d.error());
        fallback = d.value();
        hasFallback = true;
    }
    std::map<std::string, MockReply> byText;
    if (s.contains("briefs")) {  // brief text -> reply
        for (const auto& [brief, reply] : s["briefs"].asObject()) {
            auto m = mockReply(reply);
            if (!m.ok()) return R(m.error());
            Cell c;
            c.brief = brief;
            auto t = cellRequestText(c);
            if (!t.ok()) return R(t.error());
            byText[sha256Hex(t.value())] = m.value();
        }
    }
    return R(std::unique_ptr<Route>(new MockRoute(std::move(byText), std::move(fallback), hasFallback, sha256Hex(text.value()))));
}

}  // namespace mg::ai::factory
