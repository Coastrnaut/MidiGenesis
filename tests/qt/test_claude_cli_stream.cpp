// MG-1207: Claude Code stream-json parser over hand-written fixtures (no real data; every result is a mock).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QtTest>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/claude_cli.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::test::cli;

namespace {

CliExpectations pinned() {
    CliExpectations e;
    e.model = "claude-opus-5-5";
    return e;
}

CliStreamRecord parseFixture(const char* name, const CliExpectations& e = pinned()) {
    const QByteArray b = readAll(fixture(name));
    return parseCliStream(std::string_view(b.constData(), static_cast<std::size_t>(b.size())), e, true);
}

QString code(const CliStreamRecord& r) { return QString::fromStdString(r.response.failure.code); }

}  // namespace

class TestClaudeCliStream : public QObject {
    Q_OBJECT
private slots:
    // ---- US1 ----
    void successFixture() {
        const CliStreamRecord r = parseFixture("success.jsonl");
        QVERIFY2(r.response.ok, r.response.failure.code.c_str());
        QCOMPARE(QString::fromStdString(r.response.text), QString("Fake plan text for tests."));
        QCOMPARE(r.response.stopReason, StopReason::EndTurn);
        QVERIFY(!r.stopReasonInferred);
        QVERIFY(r.response.usage.reported);
        QCOMPARE(r.response.usage.inputTokens, std::int64_t(120));
        QCOMPARE(r.response.usage.outputTokens, std::int64_t(8));
        QCOMPARE(QString::fromStdString(r.response.model), QString("claude-opus-5-5"));
        QCOMPARE(QString::fromStdString(r.response.requestId), QString("fake-session-0001"));
        QCOMPARE(QString::fromStdString(r.response.providerName), QString("claude-code-cli"));
        QCOMPARE(r.response.providerKind, ProviderKind::Claude);
        QVERIFY(r.response.isMock && r.mock);
        QCOMPARE(QString::fromStdString(r.cliVersion), QString("0.0.0-fake"));
        QCOMPARE(QString::fromStdString(r.authSource), QString("none"));
        QCOMPARE(r.numTurns, 1);
        QVERIFY(r.costEstimateUsd && qFuzzyCompare(*r.costEstimateUsd, 0.0012));
        QCOMPARE(QString::fromStdString(r.resultSubtype), QString("success"));
        QCOMPARE(r.lines, 3);
    }
    void toolCallsAndThinkingIgnored() {
        CliExpectations e = pinned();
        e.allowedTools = {"mcp__mgcell__score_summary"};
        e.allowedMcpServers = {"mgcell"};
        const CliStreamRecord r = parseFixture("tool_use.jsonl", e);
        QVERIFY2(r.response.ok, r.response.failure.code.c_str());
        QCOMPARE(r.response.toolCalls.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(r.response.toolCalls[0].id), QString("toolu_2"));
        QCOMPARE(QString::fromStdString(r.response.toolCalls[0].name), QString("mcp__mgcell__score_summary"));
        QVERIFY(r.response.toolCalls[0].input.isObject());
        QCOMPARE(r.response.stopReason, StopReason::ToolUse);
        QCOMPARE(r.numTurns, 3);
        QCOMPARE(r.permissionDenials, 1);
        QCOMPARE(QString::fromStdString(r.response.text), QString("final"));
        QVERIFY(streamRecordJson(r).dump().find("SECRET-THOUGHT") == std::string::npos);
        QVERIFY(r.response.text.find("SECRET-THOUGHT") == std::string::npos);
        // the same stream without the tool in the expectations is void
        const CliStreamRecord v = parseFixture("tool_use.jsonl");
        QCOMPARE(code(v), QString("cli.isolation_void"));
        QCOMPARE(QString::fromStdString(v.voidRule), QString("tools"));
    }
    void inferredStopReason() {
        const CliStreamRecord r = parseFixture("no_stop_reason.jsonl");
        QVERIFY(r.response.ok);
        // MG-4619 FR-001: no stop reported stays "not reported", never a guessed end_turn
        QCOMPARE(r.response.stopReason, StopReason::None);
        QCOMPARE(QString::fromStdString(r.response.stopReasonRaw), QString());
        QVERIFY(r.stopReasonInferred);
        // usage falls back to the assistant sum when the result has none
        QVERIFY(r.response.usage.reported);
        QCOMPARE(r.response.usage.inputTokens, std::int64_t(50));
        QVERIFY(!r.costEstimateUsd);
    }
    // MG-4619 FR-002: a success with no text, no tool call and a complete stop is an empty reply, not an answer
    void emptyResult() {
        const CliStreamRecord r = parseFixture("empty_result.jsonl");
        QVERIFY(!r.response.ok);
        QCOMPARE(code(r), QString("cli.empty_reply"));
        QCOMPARE(r.response.failure.kind, FailureKind::MalformedResponse);
        QVERIFY(!r.response.failure.retryable);
        QVERIFY(r.response.usage.reported);
        QCOMPARE(r.response.usage.inputTokens, std::int64_t(120));
        // an empty reply cut at the limit is a cut reply, not an empty one
        const CliStreamRecord cut = parseFixture("factory_truncated_empty.jsonl");
        QVERIFY2(cut.response.ok, cut.response.failure.code.c_str());
        QCOMPARE(cut.response.stopReason, StopReason::MaxTokens);
    }
    // MG-4619 FR-003: a reply cut at the limit stays an ok reply that says so; the caller decides
    void maxTokensKept() {
        const CliStreamRecord r = parseFixture("max_tokens.jsonl");
        QVERIFY2(r.response.ok, r.response.failure.code.c_str());
        QCOMPARE(r.response.stopReason, StopReason::MaxTokens);
        QCOMPARE(QString::fromStdString(r.response.stopReasonRaw), QString("max_tokens"));
        QVERIFY(!r.stopReasonInferred);
    }
    void auxModelsAndUnknownEvents() {
        const CliStreamRecord r = parseFixture("aux_models.jsonl");
        QVERIFY2(r.response.ok, r.response.failure.code.c_str());
        QCOMPARE(r.response.usage.inputTokens, std::int64_t(40));  // modelUsage of the pinned model, not result.usage
        QCOMPARE(r.response.usage.outputTokens, std::int64_t(4));
        QCOMPARE(r.response.usage.cacheReadInputTokens, std::int64_t(7));
        QCOMPARE(r.response.usage.cacheCreationInputTokens, std::int64_t(3));
        QCOMPARE(r.auxModels.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(r.auxModels[0]), QString("claude-haiku-4-5"));
        QCOMPARE(r.unknownEvents, 1);
    }

    // MG-4369: Claude Code's own repeats are counted by error and status in the stream record ("repeats", the one name on
    // every route); a stream without such a line says 0, so 0 means "measured, none". The counted lines are no unknown events.
    void apiRetriesAreCounted() {
        const CliStreamRecord two = parseFixture("api_retry_two.jsonl");
        QVERIFY2(two.response.ok, two.response.failure.code.c_str());
        const Json j = streamRecordJson(two);
        QVERIFY2(j["repeats"].isObject(), j.dump().c_str());
        QCOMPARE(j["repeats"]["count"].asInt(-1), std::int64_t(2));
        const Json& lines = j["repeats"]["lines"];
        QVERIFY(lines.isArray() && lines.asArray().size() == 2);
        QCOMPARE(QString::fromStdString(lines.asArray()[0]["error"].asString()), QString("unknown"));
        QVERIFY(lines.asArray()[0]["status"].isNull());
        QCOMPARE(QString::fromStdString(lines.asArray()[1]["error"].asString()), QString("rate_limit"));
        QCOMPARE(lines.asArray()[1]["status"].asInt(), std::int64_t(429));
        QCOMPARE(two.unknownEvents, 0);  // unknown_events drops by the counted lines
        const Json none = streamRecordJson(parseFixture("success.jsonl"));
        QCOMPARE(none["repeats"]["count"].asInt(-1), std::int64_t(0));
    }
    // MG-4369: a network fault is its own failure, found by the stream's structure (Claude Code's error mark without an HTTP
    // status), and says what had come back before the break. Whether the request was processed is not known, so it is never
    // marked for a repeat. The words alone decide nothing. 429 and 529 stay refusals of the server.
    void networkFaultSaysWhatCameBack() {
        for (const auto& [file, back] : {std::pair{"net_fault_nothing.jsonl", "nothing"}, std::pair{"net_fault_text.jsonl", "text"},
                                         std::pair{"net_fault_usage.jsonl", "usage"}}) {
            const CliStreamRecord r = parseFixture(file);
            QVERIFY2(!r.response.ok, file);
            QCOMPARE(code(r), QString("cli.network"));
            QVERIFY(!r.response.failure.retryable);
            QCOMPARE(QString::fromStdString(streamRecordJson(r)["network"]["came_back"].asString()), QString(back));
        }
        // research ruling 262: an error class not known here is uncertain, never a network fault; the recorded output-limit
        // shape (max_output_tokens, terminal_reason api_error, no status) keeps its ending
        QCOMPARE(code(parseFixture("net_fault_other_class.jsonl")), QString("cli.uncertain"));
        QVERIFY(streamRecordJson(parseFixture("net_fault_other_class.jsonl"))["network"].isNull());
        QVERIFY(code(parseFixture("factory_limit_error_thinking.jsonl")) != QString("cli.network"));
        QVERIFY(streamRecordJson(parseFixture("factory_limit_error_thinking.jsonl"))["network"].isNull());
        QCOMPARE(code(parseFixture("net_fault_words_only.jsonl")), QString("cli.error_result"));
        QVERIFY(streamRecordJson(parseFixture("net_fault_words_only.jsonl"))["network"].isNull());
        QCOMPARE(code(parseFixture("rate_429.jsonl")), QString("cli.rate_limited"));
        QCOMPARE(code(parseFixture("overloaded.jsonl")), QString("cli.overload"));
        QVERIFY(streamRecordJson(parseFixture("success.jsonl"))["network"].isNull());
    }

    // ---- US2 ----
    void errorEndings() {
        struct C {
            const char* file;
            const char* code;
            FailureKind kind;
        };
        const C cases[] = {
            {"max_turns.jsonl", "cli.max_turns", FailureKind::LimitExceeded},
            {"max_budget.jsonl", "cli.max_budget", FailureKind::LimitExceeded},
            {"exec_error.jsonl", "cli.execution_error", FailureKind::ServerError},
            {"usage_limit.jsonl", "cli.usage_limit", FailureKind::SpendLimit},
            {"error_other.jsonl", "cli.error_result", FailureKind::ServerError},
        };
        for (const auto& c : cases) {
            const CliStreamRecord r = parseFixture(c.file);
            QVERIFY2(!r.response.ok, c.file);
            QCOMPARE(code(r), QString(c.code));
            QCOMPARE(r.response.failure.kind, c.kind);
        }
        QVERIFY(!parseFixture("usage_limit.jsonl").response.failure.retryable);
    }

    // MG-4047: every wording of the error page, as Claude Code's own error result
    void limitWordings() {
        const QList<QByteArray> lines = readAll(fixture("limit_wordings.jsonl")).trimmed().split('\n');
        QVERIFY(lines.size() >= 40);
        const auto stream = [](const std::string& model, const std::string& text, const char* servedBy, const std::string& result) {
            Json init(JsonObject{{"type", Json("system")}, {"subtype", Json("init")}, {"session_id", Json("s")}, {"model", Json(model)},
                                 {"tools", Json::array()}, {"mcp_servers", Json::array()}, {"plugins", Json::array()}, {"apiKeySource", Json("none")}});
            Json part(JsonObject{{"type", Json("text")}, {"text", Json(text)}});
            Json msg(JsonObject{{"type", Json("assistant")},
                                {"message", Json(JsonObject{{"id", Json("m")}, {"model", Json(servedBy)}, {"content", Json(JsonArray{part})}})}});
            Json end(JsonObject{{"type", Json("result")}, {"subtype", Json("success")}, {"is_error", Json(true)}, {"num_turns", Json(1)},
                                {"result", Json(result)}});
            return init.dump() + "\n" + msg.dump() + "\n" + end.dump() + "\n";
        };
        const auto oldRule = [](const QString& t) {  // the planted fault: the three wordings known before
            const QString s = t.toLower();
            return s.contains("usage limit") || s.contains("hit your limit") || s.contains("limit reached");
        };
        int missedBefore = 0;
        for (const QByteArray& raw : lines) {
            const Json w = Json::parse(raw.toStdString()).value();
            const std::string kind = w["kind"].asString(), text = w["text"].asString(), pin = w["pinned"].asString();
            CliExpectations e;
            e.model = pin;
            const CliStreamRecord r = parseCliStream(stream(pin, text, kCliSyntheticModel, text), e, true);
            QVERIFY2((!r.response.ok && !r.response.failure.retryable) || kind == "none", text.c_str());
            if (kind == "none" || kind == "throttle" || kind == "login" || kind == "overload") {
                QVERIFY2(r.limit.kind.empty() && !streamRecordJson(r).contains("limit"), text.c_str());
                QVERIFY2(code(r) == QString(kind == "none" ? "cli.error_result" : kind == "throttle" ? "cli.rate_limited" : kind == "login" ? "cli.login" : "cli.overload"),
                         text.c_str());
                QVERIFY2(r.response.failure.kind == (kind == "none" ? FailureKind::ServerError : kind == "throttle" ? FailureKind::RateLimited
                                                     : kind == "login" ? FailureKind::Authentication : FailureKind::Overloaded), text.c_str());
                QCOMPARE(r.errorKey.empty(), kind != "none");  // only an error that no rule knows has a key
                continue;
            }
            if (!oldRule(QString::fromStdString(text))) ++missedBefore;
            QVERIFY2(r.limit.kind == kind, text.c_str());
            QCOMPARE(r.response.failure.kind, FailureKind::SpendLimit);
            QCOMPARE(code(r), QString::fromStdString(kind == "unknown" ? std::string("cli.usage_limit") : "cli." + kind + "_limit"));
            QCOMPARE(QString::fromStdString(r.limit.model), QString::fromStdString(w["model"].asString()));
            QCOMPARE(QString::fromStdString(r.limit.resetText), QString::fromStdString(w["reset_text"].asString()));
            QCOMPARE(r.limit.resetsAt, std::int64_t(0));  // the page's wordings give no time zone; none is guessed
            QCOMPARE(QString::fromStdString(streamRecordJson(r)["limit"]["kind"].asString()), QString::fromStdString(kind));

            // The same words from the model are an answer, whether the run ended well or with another error.
            const std::string song = "SONG \"x\"\n# " + text + "\nEND OF SONG";
            const CliStreamRecord other = parseCliStream(stream(pin, song, pin.c_str(), "API Error: planted"), e, true);
            QCOMPARE(code(other), QString("cli.error_result"));
            const CliStreamRecord repeated = parseCliStream(stream(pin, song, pin.c_str(), song), e, true);
            QCOMPARE(code(repeated), QString("cli.error_result"));
            std::string good = stream(pin, song, pin.c_str(), song);
            good.replace(good.find("\"is_error\":true"), 15, "\"is_error\":false");
            const CliStreamRecord answer = parseCliStream(good, e, true);
            QVERIFY2(answer.response.ok && answer.limit.kind.empty(), text.c_str());
        }
        QVERIFY2(missedBefore >= 15, qPrintable(QString::number(missedBefore)));
        QCOMPARE(cliErrorKey("API Error: planted (request req_12ab)"), cliErrorKey("API Error: planted (request req_99zz)"));
        QVERIFY(cliErrorKey("API Error: planted") != cliErrorKey("API Error: another"));
        // The older form with the reset time in seconds, and a name that the page does not list
        QCOMPARE(parseFixture("usage_limit.jsonl").limit.resetsAt, std::int64_t(1765500000));
        QCOMPARE(cliLimitFromText("You've hit your lunar limit", "claude-opus-5-5").kind, std::string("unknown"));
        QCOMPARE(cliLimitFromText("You've hit your Fable limit", "claude-opus-5-5").kind, std::string("unknown"));
        QCOMPARE(cliLimitFromText("You've hit your monthly spend limit \xC2\xB7 your session limit resets 3:45pm", "claude-opus-5-5").kind,
                 std::string("credit"));
        QVERIFY(cliLimitFromText("API Error: the answer exceeded the 9 output token maximum", "claude-opus-5-5").kind.empty());
    }

    // MG-4047: a rejected rate-limit event names the limit before the words do, and only for an error result
    void limitEvents() {
        const CliStreamRecord f = parseFixture("limit_event.jsonl");
        QCOMPARE(code(f), QString("cli.session_limit"));
        QCOMPARE(f.limit.source, std::string("event"));
        QCOMPARE(f.limit.resetsAt, std::int64_t(1798040700));
        const QByteArray base = readAll(fixture("limit_event.jsonl"));
        const auto with = [&](const char* type, const char* words, const char* status = "rejected") {
            QByteArray b = base;
            b.replace("five_hour", type).replace("API Error: planted words that name no limit", words).replace("\"rejected\"", QByteArray("\"") + status + "\"");
            return parseCliStream(std::string_view(b.constData(), static_cast<std::size_t>(b.size())), pinned(), true);
        };
        const char* plain = "API Error: planted";
        const std::pair<const char*, const char*> kinds[] = {{"five_hour", "session"}, {"seven_day", "weekly"}, {"seven_day_opus", "model"},
                                                             {"seven_day_sonnet", "model"}, {"overage", "credit"}, {"new_type", "unknown"}, {"", "unknown"}};
        for (const auto& [type, kind] : kinds) {
            const CliStreamRecord r = with(type, plain);
            QVERIFY2(!r.response.ok && r.limit.kind == kind && r.limit.source == "event" && !r.response.failure.retryable, type);
        }
        QCOMPARE(with("seven_day_opus", plain).limit.model, std::string("opus"));
        // the event decides the kind, the words give the reset text; an unreadable type leaves the kind to the words
        const CliStreamRecord both = with("seven_day", "You've hit your session limit \xC2\xB7 resets 3:45pm");
        QCOMPARE(both.limit.kind, std::string("weekly"));
        QCOMPARE(both.limit.resetText, std::string("3:45pm"));
        QCOMPARE(with("new_type", "You've hit your weekly limit").limit.kind, std::string("weekly"));
        // no rejection, another kind of ending, a good ending: no limit
        QCOMPARE(code(with("five_hour", plain, "allowed_warning")), QString("cli.error_result"));
        QCOMPARE(code(with("five_hour", "API Error: the answer exceeded the 9 output token maximum")), QString("cli.error_result"));
        QByteArray good = base;
        good.replace("\"is_error\":true", "\"is_error\":false");
        const CliStreamRecord song = parseCliStream(std::string_view(good.constData(), static_cast<std::size_t>(good.size())), pinned(), true);
        QVERIFY(song.response.ok && song.limit.kind.empty());
        QByteArray broken = base;
        broken.replace("\"subtype\":\"success\"", "\"subtype\":\"error_during_execution\"");
        QCOMPARE(code(parseCliStream(std::string_view(broken.constData(), static_cast<std::size_t>(broken.size())), pinned(), true)), QString("cli.session_limit"));
    }

    // ---- US3 ----
    void brokenStreams() {
        QCOMPARE(code(parseFixture("truncated.jsonl")), QString("cli.uncertain"));
        QCOMPARE(parseFixture("truncated.jsonl").response.failure.kind, FailureKind::MalformedResponse);
        QCOMPARE(code(parseCliStream("", pinned(), true)), QString("cli.uncertain"));
        QCOMPARE(code(parseCliStream("\n\r\n  \n", pinned(), true)), QString("cli.uncertain"));
        const CliStreamRecord m = parseFixture("malformed.jsonl");
        QCOMPARE(code(m), QString("cli.malformed"));
        QVERIFY(QString::fromStdString(m.response.failure.message).contains("line 2"));
        QVERIFY(m.response.failure.message.find("MALFORMED-LINE-TEXT") == std::string::npos);
        QVERIFY(streamRecordJson(m).dump().find("MALFORMED-LINE-TEXT") == std::string::npos);
        QCOMPARE(code(parseFixture("model_swap.jsonl")), QString("cli.model_swap"));
        // MG-3912: Claude Code's own message is no model; every other name still counts, also beside it
        const QByteArray limit = readAll(fixture("factory_limit_error_thinking.jsonl"));
        const auto parse = [](const QByteArray& b, const CliExpectations& e) {
            return parseCliStream(std::string_view(b.constData(), static_cast<std::size_t>(b.size())), e, true);
        };
        QCOMPARE(code(parse(limit, pinned())), QString("cli.error_result"));
        QCOMPARE(parse(limit, pinned()).servedModels, std::vector<std::string>{"claude-opus-5-5"});
        QByteArray other = limit;
        const qsizetype at = other.lastIndexOf("\"model\":\"claude-opus-5-5\"");  // the last reply of the model
        QVERIFY(at > 0);
        other.replace(at, int(qstrlen("\"model\":\"claude-opus-5-5\"")), "\"model\":\"claude-sonnet-5\"");
        QCOMPARE(code(parse(other, pinned())), QString("cli.model_swap"));
        CliExpectations fable;
        fable.model = "claude-fable-5-2";
        QCOMPARE(code(parse(limit, fable)), QString("cli.model_swap"));
        QByteArray served = limit;  // the session starts with the pinned model and is served by another one
        served.replace(served.indexOf("\"model\":\"claude-opus-5-5\""), int(qstrlen("\"model\":\"claude-opus-5-5\"")), "\"model\":\"claude-fable-5-2\"");
        QCOMPARE(code(parse(served, fable)), QString("cli.model_swap"));
        QByteArray spent = readAll(fixture("usage_limit.jsonl"));  // a usage limit under that name is a usage limit
        spent.insert(spent.indexOf('\n') + 1, "{\"type\":\"assistant\",\"message\":{\"id\":\"m\",\"model\":\"<synthetic>\",\"content\":[]}}\n");
        QCOMPARE(code(parse(spent, pinned())), QString("cli.usage_limit"));
        QCOMPARE(code(parseFixture("api_key_source.jsonl")), QString("cli.api_key_source"));
        QCOMPARE(parseFixture("api_key_source.jsonl").response.failure.kind, FailureKind::PolicyRefused);
    }
    // ---- MG-4119: Claude's safety check ----
    void safetyStop() {
        for (const char* f : {"safety_stop.jsonl", "safety_stop_text.jsonl", "safety_stop_bare.jsonl"}) {
            const CliStreamRecord r = parseFixture(f);
            QVERIFY2(code(r) == "cli.safety_stop", f);  // not cli.model_swap and not cli.error_result
            QVERIFY(!r.response.ok);
            QCOMPARE(r.response.failure.kind, FailureKind::Refusal);
            QVERIFY(!r.response.failure.retryable);
            QCOMPARE(QString::fromStdString(r.response.failure.message), QString(kCliSafetyStopWords));
            const Json j = streamRecordJson(r);
            QVERIFY2(j["safety_stop"].isObject(), f);
            QVERIFY(j["safety_stop"]["stopped"].asBool());
            QCOMPARE(QString::fromStdString(j["safety_stop"]["stop_reason"].asString()), QString("refusal"));
            QVERIFY(j.dump().find("Fake explanation") == std::string::npos);  // the category only, never the explanation
        }
        const Json full = streamRecordJson(parseFixture("safety_stop.jsonl"));
        QCOMPARE(QString::fromStdString(full["safety_stop"]["category"].asString()), QString("fake_category"));
        QCOMPARE(QString::fromStdString(full["safety_stop"]["terminal_reason"].asString()), QString("api_error"));
        QCOMPARE(full["safety_stop"]["safety_stops"].asInt(), std::int64_t{2});
        QCOMPARE(full["safety_stop"]["retries"].asInt(), std::int64_t{1});
        QCOMPARE(full["refusal_retries"].asInt(), std::int64_t{1});
        const Json bare = streamRecordJson(parseFixture("safety_stop_bare.jsonl"));
        QCOMPARE(QString::fromStdString(bare["safety_stop"]["category"].asString()), QString("unknown"));
        QVERIFY(bare["safety_stop"]["safety_stops"].isNull());
        QVERIFY(!bare.contains("refusal_retries"));
        // an answer after Claude Code's own retry is ok here; the factory decides what it counts as
        const CliStreamRecord again = parseFixture("safety_stop_retry_ok.jsonl");
        QVERIFY2(again.response.ok, again.response.failure.code.c_str());
        QCOMPARE(again.refusalRetries, 1);
        QVERIFY(!again.safetyStop);
        QCOMPARE(streamRecordJson(again)["safety_stop"]["retries"].asInt(), std::int64_t{1});
        // a real other model is still a model swap (FR-003)
        QCOMPARE(code(parseFixture("model_swap.jsonl")), QString("cli.model_swap"));
        // the usage-limit rule outranks the safety stop
        QByteArray both = readAll(fixture("usage_limit.jsonl"));
        both.replace("\"is_error\":true", "\"is_error\":true,\"stop_reason\":\"refusal\"");
        QVERIFY(both.contains("\"stop_reason\":\"refusal\""));
        QCOMPARE(code(parseCliStream(std::string_view(both.constData(), static_cast<std::size_t>(both.size())), pinned(), true)), QString("cli.usage_limit"));
    }
    // MG-4047 FR-018: the real shape of a weekly limit (invented song text); a 429 with and without a rejected window.
    void weeklyLimitShape() {
        const QByteArray base = readAll(fixture("weekly_limit_shape.jsonl"));
        const auto parse = [](const QByteArray& s) { return parseCliStream(s.toStdString(), pinned(), true); };
        const CliStreamRecord w = parse(base);
        QCOMPARE(code(w), QString("cli.weekly_limit"));  // never cli.model_swap because of <synthetic>
        QCOMPARE(QString::fromStdString(w.limit.source), QString("event"));
        QCOMPARE(w.limit.resetsAt, std::int64_t{1798146000});  // from resetsAt, not from the words
        QCOMPARE(w.response.failure.kind, FailureKind::SpendLimit);
        QVERIFY(!w.response.failure.retryable);
        const QByteArray weekly = QByteArray("You've hit your weekly limit \xC2\xB7 resets Dec 24, 4pm (America/New_York)");
        const QByteArray throttle = "API Error: Server is temporarily limiting requests (not your usage limit)";
        QVERIFY(base.contains(weekly));
        QByteArray noWindow;
        for (const QByteArray& line : base.split('\n'))
            if (!line.contains("rate_limit_event") && !line.isEmpty()) noWindow += line + "\n";
        QCOMPARE(code(parse(QByteArray(noWindow).replace(weekly, throttle))), QString("cli.rate_limited"));  // 429 without a window
        QCOMPARE(code(parse(QByteArray(base).replace(weekly, throttle).replace("\"status\":\"rejected\"", "\"status\":\"allowed_warning\""))),
                 QString("cli.rate_limited"));
        QCOMPARE(code(parse(QByteArray(base).replace(weekly, throttle))), QString("cli.weekly_limit"));  // 429 with a rejected window
    }
    // MG-4745: when a usage limit ends a send, with and without a result line, for a pinned and an alias arm; an answer that
    // came after the limit's sign is never called refused.
    void usageStops() {
        CliExpectations alias;
        alias.modelAlias = "opus";
        for (const CliExpectations& e : {pinned(), alias}) {
            for (const char* f : {"usage_stop_first.jsonl", "usage_stop_thinking.jsonl", "usage_stop_text.jsonl", "usage_stop_continued.jsonl", "usage_stop_no_result.jsonl"}) {
                const CliStreamRecord r = parseFixture(f, e);
                QVERIFY2(code(r) == QString("cli.weekly_limit"), (std::string(f) + ": " + r.response.failure.code).c_str());
                QVERIFY2(r.response.failure.kind == FailureKind::SpendLimit && !r.response.failure.retryable && !r.response.ok, f);
                QVERIFY2(r.limit.resetsAt == (std::string(f) == "usage_stop_no_result.jsonl" ? 0 : std::int64_t{4070908800}), f);
                QCOMPARE(QString::fromStdString(streamRecordJson(r)["limit"]["kind"].asString()), QString("weekly"));
            }
            QCOMPARE(code(parseFixture("usage_stop_other_model.jsonl", e)), QString("cli.model_swap"));
            const CliStreamRecord paid = parseFixture("usage_event_answer.jsonl", e);
            QVERIFY2(paid.response.ok && paid.limit.kind.empty(), paid.response.failure.code.c_str());
            CliStreamRecord cut = parseFixture("usage_event_answer_no_result.jsonl", e);
            QCOMPARE(code(cut), QString("cli.uncertain"));
            QVERIFY(cut.limit.kind.empty() && !streamRecordJson(cut).contains("limit"));
            const std::string note = "; the weekly usage limit was named before the last answer";
            QVERIFY2(QString::fromStdString(cut.response.failure.message).endsWith(QString::fromStdString(note)), cut.response.failure.message.c_str());
            QVERIFY(cliMarkNoResultBreak(cut, 1, true));
            QVERIFY2(code(cut) == QString("cli.network") && QString::fromStdString(cut.response.failure.message).endsWith(QString::fromStdString(note)),
                     cut.response.failure.message.c_str());
            // extra usage was reported with the rejection: the request may have gone on, so nothing is known
            const CliStreamRecord extra = parseFixture("usage_event_extra_no_result.jsonl", e);
            QCOMPARE(code(extra), QString("cli.uncertain"));
            QVERIFY(extra.limit.kind.empty());
            QCOMPARE(QString::fromStdString(cliLimitOfReply(readAll(fixture("usage_stop_no_result.jsonl")).toStdString()).kind), QString("weekly"));
            QVERIFY(cliLimitOfReply(readAll(fixture("usage_event_answer.jsonl")).toStdString()).kind.empty());
            // a line after the sign that can't be read may be an answer: without a result line nothing is certain
            const CliStreamRecord unread = parseCliStream((readAll(fixture("usage_stop_no_result.jsonl")).trimmed() + "\n{\"type\":\"assis").toStdString(), e, true);
            QCOMPARE(code(unread), QString("cli.malformed"));
            QVERIFY(unread.limit.kind.empty());
        }
        // an answer after the event, then an error with other words: this error is not the limit
        QByteArray late = readAll(fixture("usage_event_answer.jsonl"));
        late.replace("\"is_error\":false", "\"is_error\":true").replace("\"stop_reason\":\"end_turn\"", "\"stop_reason\":\"stop_sequence\"");
        const qsizetype words = late.lastIndexOf("\"result\":\"SONG");
        QVERIFY(words > 0);
        late.replace(words, late.indexOf("\",\"stop_reason\"", words) - words, "\"result\":\"API Error: planted");
        QCOMPARE(code(parseCliStream(late.toStdString(), pinned(), true)), QString("cli.error_result"));
        const CliLimit back = cliLimitFromJson(streamRecordJson(parseFixture("usage_stop_first.jsonl"))["limit"]);
        QVERIFY(back.kind == "weekly" && back.source == "event" && back.resetsAt == 4070908800);
    }
    void retryLineIsNoContinuation() {
        const std::string retry = "{\"type\":\"user\",\"isSynthetic\":true,\"refusal_retry\":true,\"message\":{\"role\":\"user\",\"content\":[]}}";
        const std::string cont = "{\"type\":\"user\",\"isSynthetic\":true,\"message\":{\"role\":\"user\",\"content\":[]}}";
        QVERIFY(!cliSyntheticUserLine(retry));  // planted: count it as a continuation and this fails
        QVERIFY(cliRefusalRetryLine(retry));
        QVERIFY(cliSyntheticUserLine(cont));
        QVERIFY(!cliRefusalRetryLine(cont));
        QVERIFY(!cliRefusalRetryLine("{\"type\":\"user\",\"refusal_retry\":true}"));
    }
    void voidRules() {
        const std::pair<const char*, const char*> cases[] = {
            {"void_tools.jsonl", "tools"},       {"void_plugins.jsonl", "plugins"}, {"void_mcp.jsonl", "mcp_servers"},
            {"void_hook.jsonl", "hook_event"},   {"no_init.jsonl", "no_init"},
        };
        for (const auto& [file, rule] : cases) {
            const CliStreamRecord r = parseFixture(file);
            QCOMPARE(code(r), QString("cli.isolation_void"));
            QCOMPARE(r.response.failure.kind, FailureKind::PolicyRefused);
            QCOMPARE(QString::fromStdString(r.voidRule), QString(rule));
            QVERIFY(QString::fromStdString(r.response.failure.message).contains(rule));
        }
    }
    // MG-5006: a line that is no JSON object hides nothing that the other lines show; the milder ending gives way.
    void strayLineHidesNothing() {
        const auto parse = [](const QByteArray& b) { return parseCliStream(std::string_view(b.constData(), static_cast<std::size_t>(b.size())), pinned(), true); };
        const QByteArray stray = "a plugin prints {this\n";
        struct C { const char* file; const char* code; };
        const C cases[] = {{"api_key_source.jsonl", "cli.api_key_source"}, {"void_tools.jsonl", "cli.isolation_void"}, {"void_plugins.jsonl", "cli.isolation_void"},
                           {"void_mcp.jsonl", "cli.isolation_void"},       {"void_hook.jsonl", "cli.isolation_void"},  {"model_swap.jsonl", "cli.model_swap"},
                           {"usage_limit.jsonl", "cli.usage_limit"},       {"net_fault_other_class.jsonl", "cli.uncertain"},
                           {"success.jsonl", "cli.malformed"},             {"error_other.jsonl", "cli.malformed"},     {"truncated.jsonl", "cli.malformed"}};
        for (const auto& c : cases) {
            const QByteArray whole = readAll(fixture(c.file));
            for (const QByteArray& b : {QByteArray(stray + whole), QByteArray(whole + (whole.endsWith('\n') ? "" : "\n") + stray)}) {
                const CliStreamRecord r = parse(b);
                QVERIFY2(!r.response.ok, c.file);
                QVERIFY2(code(r) == c.code, qPrintable(QString("%1: %2").arg(c.file, code(r))));
                const QString said = QString::fromStdString(r.response.failure.message);
                QVERIFY2(said.contains("is not a JSON object") && !said.contains("plugin prints"), qPrintable(said));
                QVERIFY2(r.response.text.empty(), c.file);
            }
        }
        // The line that names the login cannot be read: unknown is never the subscription.
        QByteArray noLogin = readAll(fixture("success.jsonl"));
        noLogin.remove(0, 5);
        const CliStreamRecord r = parse(noLogin);
        QCOMPARE(code(r), QString("cli.isolation_void"));
        QCOMPARE(QString::fromStdString(r.voidRule), QString("no_init"));
        QVERIFY(QString::fromStdString(r.response.failure.message).contains("its login could not be read"));
        // An init line without the field is no proof of the subscription either.
        QByteArray unnamed = readAll(fixture("success.jsonl"));
        QVERIFY(unnamed.contains("\"apiKeySource\""));
        unnamed.replace("\"apiKeySource\"", "\"otherField\"");
        QCOMPARE(code(parse(unnamed)), QString("cli.api_key_source"));
    }
    // MG-5006 FR-011: endings that say nothing about the cause carry a key, so that a batch sees the same one twice.
    void sameErrorHasTheSameKey() {
        const auto key = [](const CliStreamRecord& r) { return QString::fromStdString(streamRecordJson(r)["error_key"].asString()); };
        const QString nothing = key(parseCliStream("", pinned(), true)), cutOff = key(parseFixture("truncated.jsonl")), during = key(parseFixture("exec_error.jsonl"));
        QVERIFY(!nothing.isEmpty() && !cutOff.isEmpty() && !during.isEmpty());
        QVERIFY(nothing != cutOff && cutOff != during && nothing != during);
        const QByteArray good = readAll(fixture("success.jsonl"));
        const auto stray = [&](const QByteArray& text) { return key(parseCliStream(std::string_view(text.constData(), static_cast<std::size_t>(text.size())), pinned(), true)); };
        QVERIFY(!stray("no json\n" + good).isEmpty());
        QCOMPARE(stray("no json\n" + good), stray(good + "other words\n"));  // whatever the line says and where it stands
        QByteArray other = readAll(fixture("exec_error.jsonl"));
        other.replace("\"result\":\"\"", "\"result\":\"\",\"errors\":[\"Planted trouble\"]");
        QVERIFY(key(parseCliStream(std::string_view(other.constData(), static_cast<std::size_t>(other.size())), pinned(), true)) != during);
        QCOMPARE(QString::fromStdString(streamRecordJson(parseFixture("net_fault_other_class.jsonl"))["unknown_error_class"].asString()).isEmpty(), false);
        QVERIFY(!streamRecordJson(parseFixture("error_other.jsonl")).contains("unknown_error_class"));
    }
    void precedence() {
        // tools void + API-key source + model swap + max turns: the void rule wins (FR-013)
        const CliStreamRecord r = parseFixture("precedence.jsonl");
        QCOMPARE(code(r), QString("cli.isolation_void"));
        QCOMPARE(QString::fromStdString(r.voidRule), QString("tools"));
        CliExpectations e = pinned();
        e.allowedTools = {"Bash"};
        QCOMPARE(code(parseFixture("precedence.jsonl", e)), QString("cli.api_key_source"));
    }
    void crlfAndExtraResults() {
        QByteArray b = readAll(fixture("success.jsonl"));
        b.replace("\n", "\r\n");
        b += b.mid(b.lastIndexOf("{\"type\":\"result\""));
        const CliStreamRecord r = parseCliStream(std::string_view(b.constData(), static_cast<std::size_t>(b.size())), pinned(), false);
        QVERIFY2(r.response.ok, r.response.failure.code.c_str());
        QCOMPARE(r.extraResults, 1);
        QVERIFY(!r.response.isMock);
    }

    // ---- Polish ----
    void recordJson() {
        const Json j = streamRecordJson(parseFixture("success.jsonl"));
        QCOMPARE(QString::fromStdString(j["schema"].asString()), QString("mg.claude_cli.stream_record/1"));
        QCOMPARE(QString::fromStdString(j["backend"].asString()), QString("cli"));
        QVERIFY(j["mock"].asBool());
        QCOMPARE(QString::fromStdString(j["cli_version"].asString()), QString("0.0.0-fake"));
        QCOMPARE(QString::fromStdString(j["cost_basis"].asString()), QString("estimate_subscription"));
        QVERIFY(qFuzzyCompare(j["cost_estimate_usd"].asDouble(), 0.0012));
        QCOMPARE(j["usage"]["input_tokens"].asInt(), std::int64_t(120));
        QVERIFY(j["usage"]["reported"].asBool());
        QVERIFY(!j.contains("text") && !j.contains("result"));
        QVERIFY(j.dump().find("Fake plan text") == std::string::npos);  // no reply text in the record
        QVERIFY(streamRecordJson(parseFixture("truncated.jsonl"))["cost_estimate_usd"].isNull());
    }
    void oneMebibyteUnderOneSecond() {
        const QByteArray full = readAll(fixture("success.jsonl"));
        const int cut = full.indexOf('\n') + 1;
        const QByteArray init = full.left(cut);
        const QByteArray rest = full.mid(cut);
        const QByteArray assistant = rest.left(rest.indexOf('\n') + 1);
        QByteArray big = init;
        while (big.size() < (1 << 20)) big += assistant;
        big += rest.mid(rest.indexOf('\n') + 1);
        QElapsedTimer t;
        t.start();
        const CliStreamRecord r = parseCliStream(std::string_view(big.constData(), static_cast<std::size_t>(big.size())), pinned(), true);
        QVERIFY(t.elapsed() < 1000);
        QVERIFY2(r.response.ok, r.response.failure.code.c_str());
        QVERIFY(r.lines > 1000);
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_stream, TestClaudeCliStream)
#include "test_claude_cli_stream.moc"
