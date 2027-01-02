// MG-3656: the factory run folder and the batch runner (see midigenesis/ai/factory.h and
// specs/3656-mg-3656-factory-batch). One run is one factory arm label and one pool. Each send is gated, in this order,
// by the STOP file, the PAUSE file, the cap and (routes on the subscription) consent and a fresh usage reading; its
// record is written before the send and rewritten before the line is printed; a failure is recorded, never retried.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <atomic>
#include <ctime>
#include <fstream>
#include <limits>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <mutex>
#include <thread>
#include <tuple>
#include <chrono>
#include <condition_variable>

#include "midigenesis/ai/arm_envelope.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/guard_file.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/consent_store.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

std::int64_t systemNow() { return static_cast<std::int64_t>(std::time(nullptr)); }

Status saveJson(const fs::path& p, const Json& j) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    return platform::saveAtomic(p, j.dump(1) + "\n");
}
Status saveText(const fs::path& p, const std::string& s) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    return platform::saveAtomic(p, s);
}
std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

std::string cellFolderName(int n) {
    std::string s = std::to_string(n);
    return std::string(s.size() < 3 ? 3 - s.size() : 0, '0') + s;
}
fs::path cellDir(const fs::path& run, int n) { return run / "cells" / cellFolderName(n); }
fs::path attemptDir(const fs::path& run, int n, int k) { return cellDir(run, n) / ("attempt-" + std::to_string(k)); }

int lastAttempt(const fs::path& run, int n) { return lastStartedAttempt(run, n); }

StructuredRequest requestFor(const Arm& arm, const std::string& text, const std::string& system = std::string()) {
    StructuredRequest r;
    r.model = arm.model;
    r.system = system;  // MG-3654 amendment 006: a sheet's system text ("" for create-v1)
    r.turns.push_back(ChatTurn{"user", text, {}, {}, {}});
    r.maxTokens = arm.maxTokens;
    r.role = "factory";
    r.content = SongContent::ofText(isPrivateText(system) ? system : text);
    return r;
}

// Refusals that stop the run (FR-010): spend, credit, login or usage limits. MG-4047 FR-017: decided by kind and code;
// the words are searched only in failures without a kind of their own meaning (another provider's invalid request or
// server error), never in our own messages (codes cli.* and factory.*), and "login" is no such word.
bool spendLike(const ProviderFailure& f) {
    if (f.kind == FailureKind::SpendLimit || f.kind == FailureKind::Authentication) return true;
    if (f.kind != FailureKind::InvalidRequest && f.kind != FailureKind::ServerError) return false;
    if (f.code.rfind("cli.", 0) == 0 || f.code.rfind("factory.", 0) == 0) return false;
    std::string t = f.message + " " + f.code;
    std::transform(t.begin(), t.end(), t.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (const char* w : {"usage limit", "credit balance", "spend limit", "spending limit", "usage_limit"})
        if (t.find(w) != std::string::npos) return true;
    return false;
}

std::string iso(std::int64_t t) {
    const std::tm tm = platform::utcCalendar(static_cast<std::time_t>(t));
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

struct UsageCheck {
    std::string halt;  // "" | paused | stopped
    std::string code, message;
    UsageReading reading;  // the reading the send went on (when halt is "")
};

std::optional<UsageReading> typedInReading(const fs::path& run) {
    auto j = loadJson(run / "usage.json");
    if (!j) return std::nullopt;
    UsageReading r;
    r.fiveHourPercent = (*j)["five_hour_percent"].asDouble(-1);
    if ((*j)["five_hour_reported"].isBool() && !(*j)["five_hour_reported"].asBool(true)) {  // MG-3770: weekly-only
        r.fiveHourReported = false;
        r.fiveHourPercent = 0;
    }
    r.weeklyReported = (*j)["weekly_reported"].asBool(true);  // MG-3910
    r.weeklyPercent = r.weeklyReported ? (*j)["weekly_percent"].asDouble(-1) : 0;
    r.readAt = (*j)["read_at"].asInt(0);
    r.source = (*j)["source"].asString();
    r.sendsSeen = (*j)["sends_seen"].asInt(-1);
    return r;
}

// The before/after part of a budget receipt. MG-3769, MG-3910: a figure that the reading does not have is recorded as not reported.
Json readingJson(const UsageReading& r) {
    Json j(JsonObject{{"five_hour_percent", r.fiveHourReported ? Json(r.fiveHourPercent) : Json()},
                      {"weekly_percent", r.weeklyReported ? Json(r.weeklyPercent) : Json()}, {"read_at", Json(r.readAt)}});
    if (!r.fiveHourReported) j["five_hour_reported"] = Json(false);
    if (!r.weeklyReported) j["weekly_reported"] = Json(false);
    return j;
}

UsageCheck checkUsage(const std::optional<UsageReading>& j, const Arm& arm, std::int64_t now, std::optional<std::int64_t> lastSend,
                      std::int64_t sendsStarted) {
    UsageReading r = j.value_or(UsageReading{});
    // MG-3929 FR-014: extra usage (a reply's isUsingOverage) stops the run before anything else; no figure overrules it.
    if (j && r.usingOverage)
        return {"stopped", "cli.usage.extra_usage", extraUsageText(r) + "; the run stops"};
    if (!j || !validateUsageReading(r).ok())
        return {"paused", "factory.usage_unknown",
                r.failureNote.empty()
                    ? "no valid usage reading: enter one with `factory usage --run DIR --five-hour P --weekly P`; nothing was sent"
                    : "no valid usage reading: " + r.failureNote + "; nothing was sent"};  // MG-3773
    // MG-3675 FR-010: by the per-send sequence when the reading carries one, never by whole-second times then.
    if (r.sendsSeen >= 0 ? !readingFreshBySequence(r, now, sendsStarted) : !readingFresh(r, now, lastSend))
        return {"paused", "factory.usage_stale",
                "the usage reading is older than 10 minutes or than the last send; enter a new one (a reading is valid for 10 "
                "minutes and not after a send); nothing was sent"};
    // MG-3929: a shared reading (another read's or a reply's) is valid for 300 s from its source time, also after a send.
    if (r.shared && (now - r.readAt > kUsageShareMaxAgeSeconds || r.readAt - now > 60))
        return {"paused", "factory.usage_stale", "the shared usage reading is older than 5 minutes; nothing was sent"};
    // MG-3929 FR-009 (Agent SDK SDKRateLimitEvent): "allowed" and "allowed_warning" go by the percentage; "rejected"
    // for the weekly window stops, for the five-hour window pauses until its reset.
    if (r.weeklyRejected)
        return {"stopped", "cli.usage.weekly_stop", "Claude Code rejected the send for the weekly limit (rate-limit status rejected); the run stops"};
    if (r.fiveHourRejected)
        return {"paused", "cli.usage.five_hour_pause",
                "Claude Code rejected the send for the five-hour limit; the run pauses until the five-hour reset" +
                    (r.resetsAt > 0 ? " (" + iso(r.resetsAt) + ")" : std::string()) + "; nothing was sent"};
    if (r.weeklyPercent >= kCliWeeklyStopPercent)
        return {"stopped", "cli.usage.weekly_stop", "weekly usage is at or above the 100% stop; the run stops"};
    if (r.fiveHourReported && r.fiveHourPercent >= arm.pauseLimit)  // MG-3769: a weekly-only report has no five-hour figure
        return {"paused", "cli.usage.five_hour_pause", "five-hour usage is at or above the pause limit; nothing was sent"};
    UsageCheck ok;
    ok.reading = r;
    return ok;
}

// MG-3910: the code of the limit a valid reading has reached, "" when it is under both. Weekly first, as in checkUsage.
std::string reachedLimit(const UsageReading& r, const Arm& arm) {
    if (r.weeklyRejected || r.weeklyPercent >= kCliWeeklyStopPercent) return "cli.usage.weekly_full";
    if (r.fiveHourRejected || (r.fiveHourReported && r.fiveHourPercent >= arm.pauseLimit)) return "cli.usage.five_hour_pause";
    return "";
}
std::string figures(const UsageReading& r) {
    return "five_hour=" + (r.fiveHourReported ? Json(r.fiveHourPercent).dump() : std::string("not_reported")) +
           " weekly=" + (r.weeklyReported ? Json(r.weeklyPercent).dump() : std::string("unknown"));
}

std::optional<std::int64_t> lastSendStart(const fs::path& run) {
    std::optional<std::int64_t> last;
    std::error_code ec;
    if (!fs::exists(run / "cells")) return last;
    for (const auto& c : fs::directory_iterator(run / "cells", ec))
        for (const auto& a : fs::directory_iterator(c.path(), ec))
            if (auto r = loadJson(a.path() / "record.json"); r && (*r)["started_at"].isInt())
                last = std::max(last.value_or(0), (*r)["started_at"].asInt());
    return last;
}

// MG-3909: the boundaries of model-resolved.json that no consent has accepted yet.
Json pendingOf(const Json& state) {
    JsonArray out;
    if (state.isObject() && state["boundaries"].isArray())
        for (const auto& b : state["boundaries"].asArray())
            if (b["accepted_at"].isNull()) out.push_back(b);
    return Json(std::move(out));
}

// MG-3909 (X-5): what the attempt records say about the models that answered an alias arm, oldest first. model-resolved.json is
// checked against it, and written again from it after the person's approval.
struct CountedAnswer {
    std::string model, from;  // from: the model before, when this answer was a change; "" otherwise
    std::int64_t cell = 0, attempt = 0, ended = 0;
};
std::vector<CountedAnswer> countedAnswers(const fs::path& run) {
    std::vector<CountedAnswer> out;
    std::error_code ec;
    if (!fs::exists(run / "cells", ec)) return out;
    for (const auto& c : fs::directory_iterator(run / "cells", ec))
        for (const auto& a : fs::directory_iterator(c.path(), ec)) {
            const auto loaded = loadJson(a.path() / "record.json");
            if (!loaded) continue;
            const Json r = (*loaded)["state"].asString() == "sending" ? withAcceptedJoin(a.path(), *loaded) : *loaded;  // MG-1373: from its receipt
            const std::string model = r["model_resolved"].asString();
            if (r["model_alias"].asString().empty() || model.empty()) continue;
            const bool change = r["model_boundary"].isObject();
            if (!change && !r["model_counted"].asBool(false) && r["state"].asString() != "replied") continue;
            out.push_back({model, change ? r["model_boundary"]["from"].asString() : std::string(), r["cell"].asInt(), r["attempt"].asInt(),
                           r["ended_at"].asInt()});
        }
    std::sort(out.begin(), out.end(), [](const CountedAnswer& x, const CountedAnswer& y) {
        return std::tie(x.ended, x.cell, x.attempt) < std::tie(y.ended, y.cell, y.attempt);
    });
    return out;
}

// A change that an attempt record names and model-resolved.json does not (it could not be written then) still waits for the person.
void addMissingChanges(Json& state, const std::vector<CountedAnswer>& answers) {
    const std::string current = state["model"].asString();
    JsonArray all = state["boundaries"].asArray();
    for (const auto& a : answers) {
        if (a.from.empty()) continue;
        const bool listed = std::any_of(all.begin(), all.end(), [&](const Json& b) {
            return b["from"].asString() == a.from && b["to"].asString() == a.model &&
                   (!b["accepted_at"].isInt() || b["accepted_at"].asInt() >= a.ended || current == a.model);
        });
        if (!listed)
            all.push_back(Json(JsonObject{{"from", Json(a.from)}, {"to", Json(a.model)}, {"cell", Json(a.cell)}, {"attempt", Json(a.attempt)},
                                          {"at", Json(a.ended)}, {"at_utc", Json(iso(a.ended))}, {"accepted_at", Json()}, {"accepted_at_utc", Json()}}));
    }
    state["boundaries"] = Json(std::move(all));
}

struct ModelRecord {
    Json state;           // when `problem` is not empty: made from the attempt records, every change waiting
    std::string problem;  // model-resolved.json guards an approval and does not read: nothing may be sent
    bool there = false;   // the file exists
};
ModelRecord readModelRecord(const fs::path& run, const std::string& alias) {
    const fs::path file = run / kModelResolvedFile;
    const auto answers = countedAnswers(run);
    const guard::Look look = guard::look(file, std::size_t{64} << 20, [&] { return !answers.empty(); }, [&](const std::string& text) -> std::string {
        const auto j = Json::parse(text);
        if (!j.ok() || !j.value().isObject()) return "it is damaged";
        const Json& s = j.value();
        if (s["schema"].asString() != kModelResolvedSchema || !s["model"].isString() || !s["boundaries"].isArray()) return "it is damaged";
        for (const auto& b : s["boundaries"].asArray())
            if (!b.isObject() || b["from"].asString().empty() || b["to"].asString().empty()) return "it is damaged";
        return s["model"].asString().empty() && !answers.empty() ? "it names no model" : "";
    });
    ModelRecord out;
    out.there = look.state == guard::State::Readable || look.state == guard::State::Unreadable;
    out.problem = guard::sentence(look, file, "the record of the model that answered");
    if (look.state == guard::State::Readable)
        out.state = Json::parse(look.text).value();
    else
        out.state = Json(JsonObject{{"schema", Json(kModelResolvedSchema)}, {"alias", Json(alias)}, {"model", Json("")},
                                    {"since", Json()}, {"boundaries", Json(JsonArray{})}});
    addMissingChanges(out.state, answers);
    if (!out.problem.empty() && !answers.empty()) {
        std::size_t first = answers.size() - 1;
        while (first > 0 && answers[first - 1].model == answers.back().model) --first;
        out.state["model"] = Json(answers.back().model);
        out.state["since"] = Json(JsonObject{{"cell", Json(answers[first].cell)}, {"attempt", Json(answers[first].attempt)}});
    }
    return out;
}

// The mark in model-resolved.json counts only with a consent of the same time or later: an approval that could not be stored left the
// mark behind and no consent.
bool markHolds(const Json& boundary, const std::optional<Json>& consent) {
    if (!consent) return false;
    const Json& c = *consent;
    return boundary["accepted_at"].isInt() && c["accepted_at"].isInt() && c["accepted_at"].asInt() >= boundary["accepted_at"].asInt();
}
bool consentNames(const Json& boundary, const std::optional<Json>& consent) {
    if (!consent) return false;
    const Json& c = *consent;
    if (!c["accepted_at"].isInt() || !c["model_boundaries_accepted"].isArray()) return false;
    const auto& named = c["model_boundaries_accepted"].asArray();
    return std::any_of(named.begin(), named.end(), [&](const Json& n) {
        return n["from"].asString() == boundary["from"].asString() && n["to"].asString() == boundary["to"].asString() &&
               n["cell"].asInt() == boundary["cell"].asInt() && n["attempt"].asInt() == boundary["attempt"].asInt();
    });
}

// The state as the consent has it: a change is accepted only when consent.json stands for it.
Json settledByConsent(Json state, const std::optional<Json>& consent) {
    JsonArray all = state["boundaries"].asArray();
    for (auto& b : all) {
        if (markHolds(b, consent)) continue;
        const bool named = consentNames(b, consent);
        b["accepted_at"] = named ? (*consent)["accepted_at"] : Json();
        b["accepted_at_utc"] = named ? (*consent)["accepted_at_utc"] : Json();
        if (named) state["model"] = b["to"];
    }
    state["boundaries"] = Json(std::move(all));
    return state;
}

}  // namespace

Json pendingModelBoundaries(const fs::path& runDir) {
    return pendingOf(settledByConsent(readModelRecord(runDir, "").state, loadJson(approvalFile(runDir))));
}

std::string modelRecordProblem(const fs::path& runDir) { return readModelRecord(runDir, "").problem; }

// MG-3912: the record's block of a continued answer (data-model.md of spec 3912).
static Json continuationJson(const StreamFacts& f, const std::vector<std::string>& signs, const StructuredResponse& r, const Arm& arm) {
    JsonArray why, replies;
    for (const auto& s : signs) why.push_back(Json(s));
    Json kept;
    std::int64_t pieces = 0;
    for (std::size_t i = 0; i < f.replies.size(); ++i) {
        const StreamReply& x = f.replies[i];
        pieces += !x.text.empty();
        if (!x.text.empty()) kept = Json(static_cast<std::int64_t>(i + 1));
        replies.push_back(Json(JsonObject{{"stop_reason", x.stopReason.empty() ? Json() : Json(x.stopReason)},
                                          {"output_tokens", x.outputTokens ? Json(*x.outputTokens) : Json()},
                                          {"text", Json(!x.text.empty())}, {"cut_off", Json(x.cutOff)},
                                          {"text_sha256", x.text.empty() ? Json() : Json(sha256Hex(x.text))}}));
    }
    return Json(JsonObject{{"allowed", Json(arm.allowContinuation)}, {"signs", Json(std::move(why))},
                           {"ended_by_factory", Json(r.failure.code == "cli.continued")},
                           {"num_turns", f.numTurns ? Json(*f.numTurns) : Json()},
                           {"output_tokens", f.outputTokens ? Json(*f.outputTokens) : Json()},
                           {"max_tokens", Json(arm.maxTokens)}, {"pieces", Json(pieces)}, {"replies", Json(std::move(replies))}, {"kept", kept}});
}

// MG-4283: a rerun sends the recorded text of the plan again, so a changed brief needs a new plan.
constexpr const char* kDeclinedNext = "write the brief differently in a new plan, or leave this song out";

bool networkHolds(const std::string& code) { return code == "net.offline" || code == "net.local_only"; }
// MG-4462: the codes of the login's stored usage hold (CliStudioRoute::storedUsageHold): extra usage stops, the rest pause.
// MG-4858: a start that could not be recorded pauses too: nothing was started, and the next song would meet the same.
bool usageHoldCode(const std::string& code) {
    return code == "cli.usage.extra_usage" || code == kUsageStateUnreadableCode || code == kUsageStateMissingCode || code == kUsageStartUnwritableCode ||
           code == "cli.usage.weekly_stop" || code == "cli.usage.five_hour_pause";  // MG-4858: a refused limit until its reset
}

// Extra usage and the weekly limit stop the run (exit 5); every other hold pauses it (exit 4).
static bool usageHoldStops(const std::string& code) { return code == "cli.usage.extra_usage" || code == "cli.usage.weekly_stop"; }

// MG-4858: a refused limit that the login's record still holds; it ends by itself, so --wait-for-reset waits for it.
static bool refusedLimitCode(const std::string& code) { return code == "cli.usage.weekly_stop" || code == "cli.usage.five_hour_pause"; }

// MG-4116: the codes of qt::factoryProgramRefusal, the check of the Claude Code program before every song.
static bool claudeCheckRefused(const std::string& code) {
    return code == "cli.private_folder" ||  // MG-4816: the same for every song, so the run stops instead of failing each cell
           code == "cli.cwd_in_repo" ||     // MG-4816: a code repository above the common place, the same for every song
           code == "cli.flags_missing" || code == "cli.version_unreadable" || code == "cli.binary_unreadable" ||
           code == "factory.cli_version" || code == "factory.cli_effort_unavailable";
}

// MG-5006 (ruling 360): the reply shows that the login or the session was not the one the plan names.
static bool sessionFault(const std::string& code) { return code == "cli.isolation_void" || code == "cli.api_key_source"; }

// MG-5006: failures that say nothing about the next song. Every code that no rule names stops the batch. Ruling 524: a server fault of
// the API route (HTTP status 500 to 599, whatever its code says) proves nothing about the login, so it fails its song only; nothing is
// sent again. Claude Code's failures have no HTTP status.
static bool oneSongFailure(const std::string& code, bool serverError, std::int64_t httpStatus) {
    return code == "cli.error_result" || code == "cli.execution_error" || code == "cli.max_turns" || code == "cli.continued" ||
           code == "cli.output_too_large" || code == "cli.prompt_too_long" || (serverError && httpStatus >= 500 && httpStatus <= 599);
}

static bool batchFaultCode(const std::string& code) { return sessionFault(code) || code == "cli.model_swap" || code == "cli.max_budget"; }

static std::string voidRuleWords(const std::string& rule) {
    return rule == "tools"         ? ": the session offered a tool outside the cell's tool set"
           : rule == "plugins"     ? ": the session loaded a plugin"
           : rule == "mcp_servers" ? ": the session connected an MCP server that was not allowed"
           : rule == "hook_event"  ? ": a hook ran during the session"
           : rule == "no_init"     ? ": nothing says which session and login it had"
                                   : "";
}

// What the person can do after a stop of MG-5006, in whole sentences.
static std::string batchFaultAdvice(const std::string& code) {
    if (code == "cli.isolation_void") return "Switch off in Claude Code what is named above. If nothing is named, look in stream.jsonl in that folder.";
    if (code == "cli.api_key_source")
        return "This answer may have been charged to the account of the API key: check there. Remove the key from Claude Code's settings and log in with your "
               "subscription.";
    if (code == "cli.model_swap") return "Check which models your login can use. For another model, make a new plan.";
    if (code == "cli.max_budget") return "This program sets no dollar budget: look for one in Claude Code's settings.";
    return "Read record.json in that folder.";
}

static constexpr const char* kUnreadableAdvice = "Check in Claude Code which login, plugins and hooks it uses.";

// The fault of an earlier start can't be marked as told: the person needs the name of the file that is in the way.
static std::string stopRepeatsText(const std::string& file) {
    return " This stop comes again at every start until " + file + " can be read and written.";
}

static std::string asSentence(std::string s) {
    while (!s.empty() && (s.back() == '.' || s.back() == ' ')) s.pop_back();
    return s + ".";
}

// What one more song showed, to be put behind `before`.
static std::string alsoShowedText(const std::string& before, int cell, const std::string& found) {
    const std::string song = "ong " + std::to_string(cell) + " also showed: ";
    return !before.empty() && before.back() == '.' ? " S" + song + asSentence(found) : "; s" + song + found;
}

std::string batchFaultRunCode(const std::string& code) { return batchFaultCode(code) ? "factory." + code.substr(4) : "factory.unknown_failure"; }

static bool batchFaultStop(const std::string& runCode) {
    return runCode == "factory.unknown_failure" || (runCode.rfind("factory.", 0) == 0 && batchFaultCode("cli." + runCode.substr(8)));
}

std::string batchFaultMessage(const BatchFault& f) {
    const std::string n = std::to_string(f.cell), song = "Song " + n + ": ", rerun = "`factory rerun --cell " + n + "`";
    const std::string goOn = "start the run again: it sends the songs that are left. ";
    const std::string when = f.earlier ? " This is from an earlier start, not from this one." : "";  // the person may have mended it since
    const std::string repeats = f.untoldFile.empty() ? "" : stopRepeatsText(f.untoldFile);
    if (!f.reached && !batchFaultCode(f.code)) {  // nothing was started: no answer, no payment
        std::string found = asSentence(f.found);
        found.pop_back();
        return song + found + " (" + f.code + ")." + when + (f.earlier ? " The batch stops, so that you can check it first." : " The batch stops, because the next song would meet the same.") +
               " Nothing was sent for this song. Put right what the message says, then " + goOn + rerun + " sends this one." + repeats;
    }
    std::string files;
    for (const auto& file : f.files) files += (files.empty() ? "" : ", ") + file;
    return song + asSentence(f.found) + when +
           (batchFaultCode(f.code) ? std::string(f.earlier ? " The batch stops, so that you can check it first." : " The batch stops, because the next song would go the same way.") : " No rule knows this failure (" + f.code + "), so the batch stops.") +
           (f.unreadable ? " The output is in " + f.folder + "; whether text came is not known. " : files.empty() ? " No text came; the attempt is in " + f.folder + ". " : " The text that came is in " + f.folder + " (" + files + "); it is not used as a song. ") +
           (f.unreadable ? std::string(kUnreadableAdvice) : batchFaultAdvice(f.code)) + (f.keyToo && f.code == "cli.isolation_void" ? " It also used an API key. " + batchFaultAdvice("cli.api_key_source") : "") +
           " Then " + goOn + rerun + " sends this one again, and you pay again." + repeats;
}

Outcome classify(const StructuredResponse& r, int cell, bool heldContinuation, bool reachedModel, bool stopNotReported) {
    const std::string rerun = "factory rerun --cell " + std::to_string(cell);
    if (r.ok && r.stopReason == StopReason::Refusal)
        return {"refused_by_model", "held", "", kDeclinedNext};
    // MG-3912: a continued answer is held whatever its last stop reason; other failures keep their class.
    if (heldContinuation && (r.ok || r.failure.code == "cli.continued"))
        return {"continued", "held", "", "Claude Code continued the reply past the output limit; read what came, then " + rerun};
    if (r.ok && (r.stopReason == StopReason::MaxTokens || r.stopReason == StopReason::ContextWindowExceeded))
        return {"truncated", "held", "", "the reply was cut off at the output limit; read what came, then " + rerun};
    // MG-4619 FR-010: no stop reason reported and no END OF SONG line: the reply may be cut off, so it is held, never taken as a song
    if (r.ok && stopNotReported) {
        bool ended = false;
        for (std::size_t at = 0; at <= r.text.size() && !ended;) {
            std::size_t nl = r.text.find('\n', at);
            if (nl == std::string::npos) nl = r.text.size();
            std::string line = r.text.substr(at, nl - at);
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
            while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) line.erase(0, 1);
            ended = line == "END OF SONG";
            at = nl + 1;
        }
        // MG-4619 T6 waits for the owner's yes: until then the next step is the plain rerun command, as for a malformed reply.
        if (!ended) return {"truncated", "held", "", rerun};
    }
    if (r.ok && !r.text.empty()) return {"ok", "replied", "", ""};
    if (r.ok) return {"malformed", "failed", "", rerun};
    const ProviderFailure& f = r.failure;
    if (f.kind == FailureKind::Refusal) return {"refused_by_model", "held", "", kDeclinedNext};
    // MG-4047: the refused cell stays open; only a rerun sends it again.
    const std::string again = "then " + rerun + "; factory run goes on with the cells that were not sent";
    // MG-4227, MG-4279: Offline and "Local only" pause the batch. A call that had started may be charged, so it is uncertain and a
    // rerun asks first.
    if (networkHolds(f.code)) {
        const bool local = f.code == "net.local_only";
        const std::string online = local ? "choose Approved remote in Models > Network mode, " : "turn networking on again, ";
        if (!reachedModel) return {"offline", "refused", "pause", "nothing was sent; " + online + again};
        return {"offline_stopped", "uncertain", "pause",
                std::string(local ? "the network mode Local only was chosen" : "networking was turned off") +
                    " while the call ran, so it was stopped and may be charged; check the account, " + (local ? online : std::string()) + again +
                    " (a rerun may be charged again)"};
    }
    // MG-4848: a second Ctrl+C, or the closing of the console, ended the run. The run's own halt is the Stop that came with it.
    if (f.code == "cli.ended_now") {
        if (!reachedModel) return {"ended_now", "refused", "", "nothing was sent; " + again};
        return {"ended_now", "uncertain", "",
                "you ended the run while this song was being written, so it may have been charged; check the account, " + again +
                    " (a rerun may be charged again)"};
    }
    if (usageLimitCode(f.code)) {  // MG-4745: the advice is to wait; it never names a rerun, which would pay again
        UsageLimit u;
        u.limit = limitOfCode(f.code);
        const bool session = u.limit.kind == "session";
        return {session ? "rate_limit" : "spend", "refused", session ? "pause" : "stop", limitAdvice(u, false, 0)};
    }
    // MG-4116: Claude Code changed during the run and the check before the song refused it. The next song would meet the same
    // refusal, so the run stops with the songs that are left untouched.
    // MG-4574: the command line differs from the approved plan; nothing started, the person approves the plan again.
    if (f.code == "factory.argv_mismatch") return {"argv_mismatch", "refused", "pause", "nothing was sent now; approving this plan again does not help; plan the unsent songs with "
                                                                                       "factory plan --unsent-from and approve that plan (the run's message lists them)"};
    // MG-4562: the run was told to stop between the booking of this song and its start; the reason to stop is the run's, not this song's.
    if (f.code == kRunStoppingCode) return {"run_stopping", "refused", "", "nothing was sent; read why the run stopped, " + again};
    // MG-4698: the program was ended before the request; the run pauses and the cells not sent wait. The next song would
    // meet the same computer, so nothing more is tried until the person starts the run again.
    if (f.code == "cli.job_object")
        return {"job_object", "refused", "pause", "nothing was sent: this computer could not start Claude Code in a way that lets the program end it safely; " + again};
    // MG-4462: the stored usage hold, at the runner's look before the song or the route's last look before the start: one mapping.
    if (usageHoldCode(f.code))
        return {"usage_hold", "refused", usageHoldStops(f.code) ? "stop" : "pause",
                (usageHoldStops(f.code) || f.code == "cli.usage.five_hour_pause" ? "wait until the usage hold ends, " : "do what the message says, ") + again};
    // MG-1228: the run folder's AI call log could not be written, so nothing was started or sent. Every later song would meet
    // the same refusal, so the run stops with the songs that are left untouched.
    if (f.code == "identity.write_failed")
        return {"other", "refused", "stop", "nothing was sent; make the run folder's provider-calls.jsonl writable (free disk space, clear read-only), " + again};
    if (claudeCheckRefused(f.code))
        return {"other", "refused", "stop", "read the message (a new Claude Code version is a new plan), " + again};
    if (f.code == "cli.login") return {"spend", "refused", "stop", "log in to Claude Code again, " + again};
    // MG-4369: the connection broke during the send. The request may have been processed (and used allowance), so the cell is
    // uncertain and is never sent again by itself; the batch pauses as for a rate limit and then goes on with the cells not sent.
    if (f.code == "cli.network")
        return {"network", "uncertain", "pause",
                "the connection broke during the send and the request may have been processed; check the account, " + again +
                    " (sending it again can cost again)"};
    // MG-4047 FR-017: a rate limit or an overload pauses, whatever its words say
    if (f.kind == FailureKind::RateLimited || f.kind == FailureKind::Overloaded) return {"rate_limit", "refused", "pause", "wait a while, " + again};
    if (spendLike(f)) return {"spend", "refused", "stop", "wait for the limit to reset or raise it, " + again};
    if (f.code == "cli.malformed" || f.code == "cli.uncertain")  // MG-4409 amendment 001: it may be paid for; the rerun asks (endNotKnown)
        return {"malformed", "failed", "", uncertainNextAction(cell, {}, false)};
    if (f.kind == FailureKind::MalformedResponse) return {"malformed", "failed", "", rerun};
    if (f.kind == FailureKind::Timeout) return {"timeout", "uncertain", "", "the call passed its wall limit and was ended with all it started; " + rerun};
    if (oneSongFailure(f.code, f.kind == FailureKind::ServerError, f.httpStatus)) return {"other", "failed", "", "read the record, then " + rerun};
    if (!reachedModel && !batchFaultCode(f.code)) return {"other", "failed", "stop", "nothing was sent for this song; put right what the message says, " + again};
    return {"other", "failed", "stop", batchFaultAdvice(f.code) + " Then start the run again: it sends the songs that are left. " + rerun + " sends this one again" +
                                           (reachedModel ? ", and you pay again" : "")};
}

std::optional<BatchFault> storedStreamFault(const fs::path& runDir, int cell, int attempt) {
    const fs::path dir = attemptDir(runDir, cell, attempt), file = dir / "stream.jsonl";
    std::error_code ec;
    if (!fs::exists(file, ec) && !ec) return std::nullopt;
    BatchFault f;
    f.cell = cell;
    f.attempt = attempt;
    f.folder = "cells/" + dir.parent_path().filename().generic_string() + "/" + dir.filename().generic_string();
    std::string stream;
    const auto size = fs::file_size(file, ec);
    std::ifstream in(file, std::ios::binary);
    if (!ec && in) {
        stream.resize(static_cast<std::size_t>(std::min<std::uintmax_t>(size, kCliMaxStreamBytes)));
        in.read(stream.data(), static_cast<std::streamsize>(stream.size()));
        stream.resize(static_cast<std::size_t>(in.gcount()));
    }
    if (ec || !in.is_open() || in.bad()) {  // unknown is never taken for the subscription
        f.code = "cli.isolation_void";
        f.found = "Claude Code's output (stream.jsonl) can't be read, so nothing says which session and login it had";
        f.unreadable = true;
        f.nextAction = std::string(kUnreadableAdvice) + " Then start the run again: it sends the songs that are left. factory rerun --cell " + std::to_string(cell) +
                       " sends this one again, and you pay again";
        return f;
    }
    const std::size_t lines = stream.rfind('\n') == std::string::npos ? 0 : stream.rfind('\n') + 1;
    if (lines < stream.size() && !Json::parse(stream.substr(lines)).ok()) stream.resize(lines);  // the program ended while this line was written
    if (stream.find_first_not_of(" \t\r\n") == std::string::npos) return std::nullopt;
    const auto pin = loadJson(runDir / "run.json");
    const std::string model = pin ? (*pin)["arm"]["model"].asString() : std::string();
    CliExpectations expect;
    (isCliModelAlias(model) ? expect.modelAlias : expect.model) = model;
    CliStreamRecord seen = parseCliStream(stream, expect, false);
    StructuredResponse& resp = seen.response;
    if (resp.ok) return std::nullopt;
    if (resp.failure.code == "cli.uncertain" && !seen.unknownErrorClass.empty())  // as the live answer
        resp.failure = makeFailure(FailureKind::ServerError, "cli.unknown_error", resp.failure.message);
    if (seen.safetyStop && !batchFaultCode(resp.failure.code)) return std::nullopt;
    const Outcome oc = classify(resp, cell, false, true, false);
    if (oc.cls != "other" || oc.runEffect != "stop") return std::nullopt;
    f.code = resp.failure.code;
    f.found = resp.failure.message;
    f.keyToo = !seen.authSource.empty() && seen.authSource != "none";
    f.nextAction = oc.nextAction;
    const StreamFacts facts = streamFacts(stream);
    for (std::size_t i = 0; i < facts.replies.size(); ++i)
        if (!facts.replies[i].text.empty()) {
            f.files.push_back("reply-" + std::to_string(i + 1) + ".txt");
            f.texts.push_back(facts.replies[i].text);
        }
    return f;
}

// Has a run ended after this attempt? Its last message then named the fault. A runner that another one replaced told nobody.
static bool runEndedAfter(const std::string& log, const BatchFault& f) {
    std::size_t ended = log.rfind("\trunner_end\t");
    while (ended != std::string::npos && log.substr(ended, log.find('\n', ended) - ended).find("factory.runner_superseded") != std::string::npos)
        ended = ended == 0 ? std::string::npos : log.rfind("\trunner_end\t", ended - 1);
    if (ended == std::string::npos) return false;
    const std::size_t song = log.rfind("\t" + std::to_string(f.cell) + "\t" + std::to_string(f.attempt) + "\t");
    return song == std::string::npos ? log.find("\tstop\t0\t0\tstopped\t" + batchFaultRunCode(f.code)) != std::string::npos : ended > song;
}

std::vector<BatchFault> untoldFaults(const fs::path& runDir) {
    std::vector<BatchFault> out;
    const auto cells = cellStates(runDir);
    if (!cells.ok()) return out;
    std::optional<std::string> log;
    bool logUnread = false;
    for (const auto& c : cells.value()) {
        if (c.attempt == 0) continue;
        const fs::path dir = attemptDir(runDir, c.number, c.attempt);
        const auto rec = loadJson(dir / "record.json");
        if (!rec || !rec->isObject()) continue;
        std::optional<Json> outcome = rec;
        if ((*rec)["state"].asString() == "sending") {
            outcome = loadJson(dir / "recovery.json");
            if (!outcome) {  // not recovered yet: no run can have told it
                if (fs::exists(dir / kReplyReceiptFile) && replyReceiptMismatch(runDir, c.number, c.attempt, *rec).empty()) continue;
                if (auto f = storedStreamFault(runDir, c.number, c.attempt)) {
                    f->earlier = true;
                    f->untoldFile = f->folder + "/recovery.json";  // after recoverSending: it could not be written, or can't be read
                    out.push_back(std::move(*f));
                }
                continue;
            }
        }
        const Json& o = *outcome;  // read only: [] on a changeable object would add keys
        BatchFault f;
        f.cell = c.number;
        f.attempt = c.attempt;
        f.code = o["code"].asString();
        if (o["state"].asString() != "failed" || o["class"].asString() != "other" || f.code.empty() ||
            oneSongFailure(f.code, o["failure"]["kind"].asString() == failureKindName(FailureKind::ServerError), o["failure"]["http_status"].asInt(0))) continue;
        if (!log) {
            auto text = platform::readLimited(runDir / "events.log", std::size_t{64} << 20);
            std::error_code none;
            logUnread = !text.ok() && fs::exists(runDir / "events.log", none);
            log = text.ok() ? std::move(text).take() : std::string();
        }
        if (runEndedAfter(*log, f)) continue;
        f.earlier = true;
        if (logUnread) f.untoldFile = "events.log";
        f.unreadable = o["output_unreadable"].asBool(false);
        f.found = o["failure"]["message"].asString(f.code);
        f.folder = "cells/" + dir.parent_path().filename().generic_string() + "/" + dir.filename().generic_string();
        for (const auto& file : o["stopped_text"]["files"].asArray()) f.files.push_back(file.asString());
        const std::string auth = o.contains("auth_source") ? o["auth_source"].asString() : o["send_identity"]["cell"]["stream"]["auth_source"].asString();
        f.keyToo = !auth.empty() && auth != "none";
        f.reached = !f.files.empty() || o["bench"]["reached_model"].asBool(true) || fs::exists(dir / "stream.jsonl");
        out.push_back(std::move(f));
    }
    return out;
}

std::int64_t sessionLimitUntil(const fs::path& run, std::int64_t now) {
    std::int64_t until = 0;
    auto pin = loadJson(run / "run.json");
    if (!pin) return 0;
    const auto login = cliConfigDir();
    for (const auto& row : (*pin)["cells"].asArray()) {
        const int n = static_cast<int>(row["number"].asInt());
        for (int k = lastAttempt(run, n); k > 0; --k) {
            auto rec = loadJson(attemptDir(run, n, k) / "record.json");
            if (!rec || (*rec)["limit"]["kind"].asString() != "session") continue;
            if ((*rec)["route_assigned"].asString() == "cli" && login.ok() && !configDirDiffers(*rec, login.value()).empty()) continue;  // MG-3911: another login's limit
            const std::int64_t resets = (*rec)["limit"]["resets_at"].asInt(0);
            if (resets > now && resets <= (*rec)["ended_at"].asInt(0) + kSessionLimitMaxSeconds) until = std::max(until, resets);
        }
    }
    return until;
}

// MG-4210 FR-010: the dialect that an earlier run of this folder was given, when its plan names none: from dialect.json, or for a run
// of an older program from its summary file. "": none yet.
static Result<std::string> keptDialect(const fs::path& runDir) {
    const auto known = [](const std::string& d) { return d == "funk" || d == "industrial" || d == "mixed"; };
    const fs::path file = runDir / kRunDialectFile;
    std::error_code ec;
    if (fs::exists(file, ec) || ec) {
        const auto kept = loadJson(file);
        const std::string d = kept ? (*kept)["dialect"].asString() : std::string();
        if (!known(d))
            return Result<std::string>::fail("factory.dialect_unreadable", "dialect.json in the run folder names no dialect that can be read; it keeps the dialect of "
                                                                           "the earlier runs. Put it back or plan a new folder; nothing was sent");
        return d;
    }
    if (const auto summary = loadJson(runDir / "envelope.json"))
        if (const std::string d = (*summary)["label"]["dialect"].asString(); known(d)) return d;
    return std::string();
}

// MG-4210: the dialect of the plan; without one the dialect given to this run (or its pool's), else the kept one, else unknown.
static std::string runDialect(const Json& plan, const RunOptions& opt) {
    if (const std::string planned = plan["dialect"].asString(); !planned.empty()) return planned;
    if (!opt.planDialect.empty()) return opt.planDialect;
    if (!opt.dialect.empty() && opt.dialect != "unknown") return opt.dialect;
    const auto kept = keptDialect(opt.runDir);
    return kept.ok() && !kept.value().empty() ? kept.value() : std::string("unknown");
}

// FR-010: refuses another dialect than the kept one; with `write` also keeps the first one that is given.
static Status checkKeptDialect(const fs::path& runDir, const std::string& given, bool write, std::int64_t now) {
    const auto kept = keptDialect(runDir);
    if (!kept.ok()) return Status(kept.error());
    if (given.empty()) return okStatus();
    if (!kept.value().empty() && kept.value() != given)
        return Status::fail("factory.dialect_changed", "an earlier run of this folder read its songs in the dialect " + kept.value() + ", not " + given +
                                                           "; leave --dialect out or plan a new folder; nothing was written or sent");
    if (!write || fs::exists(runDir / kRunDialectFile)) return okStatus();
    return saveJson(runDir / kRunDialectFile, Json(JsonObject{{"schema", Json("mg.factory.run_dialect/1")}, {"dialect", Json(given)}, {"kept_at_utc", Json(iso(now))}}));
}

// MG-4574: the command line a cli cell will get, built as the route builds it (the arm's model, effort and the cell's system
// text; the flags a send passes are confirmed by the program's help before each song, so they are taken as named here).
Result<std::vector<std::string>> plannedCliArgs(const Arm& arm, const std::string& system) {
    CliInvocation inv;
    inv.model = arm.model;
    inv.allowModelAlias = true;  // MG-3909: as the factory route
    inv.systemPrompt = system;
    inv.effort = arm.effort;
    inv.support.effort = true;
    inv.support.maxTurns = true;
    inv.support.helpNotAsked = true;
    const CliArgsResult built = buildCliArgs(inv);
    if (!built.args) return Result<std::vector<std::string>>::fail(built.failure.code, built.failure.message + " (cell command line, at the plan)");
    return built.args->args;
}

// MG-4574: a plan without its pinned command lines.
static Json withoutCommandLines(const Json& pin) {
    Json copy = Json::parse(pin.dump()).value();  // a deep copy: Json copies share their object
    if (copy.contains("cells") && copy["cells"].isArray())
        for (Json& row : copy.mutObject()["cells"].mutArray())
            if (row.isObject())
                for (const char* key : {"argv_sha256", "argv", "argv_error"}) row.mutObject().erase(key);
    return copy;
}

Result<Json> planRun(const Arm& arm, const std::vector<Cell>& cells, const std::string& poolSha256, const fs::path& runDir,
                     int pilot, const std::string& purpose, const std::string& poolSchema, const std::string& protocolSha256,
                     const std::string& pinLockSha256, const Json& interleave, const Json& caps, bool replanCaps,
                     bool purposeGiven, const std::string& dialect, int planVersion, const Json& takenFrom) {
    if (const auto mine = onlyPlanned(runDir, cells, takenFrom); mine.size() != cells.size())  // MG-5386: the plan holds some songs of the list
        return planRun(arm, mine, poolSha256, runDir, pilot, purpose, poolSchema, protocolSha256, pinLockSha256, interleave, caps, replanCaps, purposeGiven, dialect,
                       planVersion, takenFrom);
    static const std::set<std::string> kPurposes{"study", "pilot", "smoke", "dev", "conformance"};
    if (!kPurposes.count(purpose))
        return Result<Json>::fail("factory.purpose", "--purpose is study, pilot, smoke, dev or conformance");
    if (pilot < 0 || pilot > static_cast<int>(cells.size()))
        return Result<Json>::fail("factory.pilot", "--pilot is 1..the number of cells");
    JsonArray rows;
    std::vector<std::string> texts;
    for (const auto& c : cells) {
        auto t = cellRequestText(c);
        if (!t.ok()) return Result<Json>(t.error());
        if (auto no = privateRefusal(SongContent::ofText(t.value() + c.system)))  // MG-4338: before the plan, the consent and any send
            return Result<Json>::fail(no->code, "cell " + std::to_string(c.number) + ": " + no->message);
        texts.push_back(t.value());
        Json row(JsonObject{{"number", Json(c.number)}, {"title", Json(c.title)}, {"seed", Json(c.seed)},
                            {"brief_sha256", Json(sha256Hex(c.brief))}, {"request_sha256", Json(sha256Hex(t.value()))}});
        if (!c.system.empty()) row["system_sha256"] = Json(sha256Hex(c.system));  // MG-3654 amendment 006
        if (!c.anchor.isNull()) row["anchor"] = c.anchor;  // MG-3686: part of the plan the person approves
        if (arm.route == "cli") {  // MG-4574: the command line is part of the plan the person approves
            auto a = plannedCliArgs(arm, c.system);
            if (!a.ok()) {  // no command line can be made (an unknown model): the route refuses the send as before; nothing is pinned
                row["argv_sha256"] = Json("");
                row["argv_error"] = Json(a.error().code);
            } else {
                row["argv_sha256"] = Json(cliArgvSha256(a.value()));
            }
            if (a.ok() && rows.empty()) {
                JsonArray argv;
                for (const auto& x : a.value()) argv.push_back(Json(x));
                row["argv"] = Json(std::move(argv));
            }
        }  // a mock arm pins no command line: its plan and its plan hash stay as before (FR-006)
        rows.push_back(std::move(row));
    }
    Json pin(JsonObject{{"schema", Json(kRunSchema)}, {"label", Json(arm.label)}, {"arm", arm.json},
                        {"pool_sha256", Json(poolSha256)}, {"pool_schema", Json(poolSchema)}, {"cells", Json(rows)}, {"pilot", Json(pilot)},
                        {"purpose", Json(purpose)}});
    if (!interleave.isNull()) pin["interleave"] = interleave;  // MG-3690: part of the plan consent approves
    if (!takenFrom.isNull()) pin["taken_from"] = takenFrom;  // MG-5386: part of it too
    if (planVersion >= kPlanVersionArgv) pin["plan_version"] = Json(kPlanVersionArgv);  // MG-4574: the hash covers the command lines
    // MG-3679: a study names its protocol and pin-lock record, both pinned; nothing is written without them.
    const auto hex64 = [](const std::string& h) {
        return h.size() == 64 && std::all_of(h.begin(), h.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
    };
    if (purpose == "study") {
        if (!hex64(protocolSha256) || !hex64(pinLockSha256))
            if (!loadJson(runDir / "run.json"))
                return Result<Json>::fail("study.unpinned", "a study needs --protocol-sha256 and --pin-lock-sha256 (64 lower-case hex "
                                                            "characters each); nothing was planned or sent");
        if (hex64(protocolSha256) && hex64(pinLockSha256))
            pin["study"] = Json(JsonObject{{"protocol_sha256", Json(protocolSha256)}, {"pin_lock_sha256", Json(pinLockSha256)}});
    } else if (!protocolSha256.empty() || !pinLockSha256.empty()) {
        return Result<Json>::fail("study.purpose", "--protocol-sha256 and --pin-lock-sha256 belong to --purpose study only");
    }
    for (const auto& part : fs::absolute(runDir)) {  // owner decision 208: the app writes nothing into MidiGenesis-out
        std::string name = part.generic_string();
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (name == "midigenesis-out")
            return Result<Json>::fail("factory.out_repo", "run folders never live in MidiGenesis-out; use a folder outside it");
    }
    const fs::path p = runDir / "run.json";
    if (auto old = loadJson(p)) {
        // MG-4574: a cli plan from before command lines were pinned is never extended or sent.
        if (arm.route == "cli")
            for (const auto& row : (*old)["cells"].asArray())
                if (!row.contains("argv_sha256"))
                    return Result<Json>::fail("factory.plan_without_argv", "this run folder was planned before command lines were pinned; plan again in "
                                                                           "a new run folder; nothing was sent");
        // MG-3690 amendment 001: an interleaved folder never changes its purpose; naming another one is refused.
        if (purposeGiven && old->contains("interleave") && (*old)["purpose"].asString() != purpose)
            return Result<Json>::fail("factory.purpose_changed", "this interleaved run is planned as purpose " + (*old)["purpose"].asString() +
                                                                     ", not " + purpose + "; plan a new folder; nothing was written or sent");
        // MG-4210: the plan was approved with its dialect; an older plan without one is not extended.
        const std::string planned = old->contains("dialect") ? (*old)["dialect"].asString() : std::string();  // [] alone would add the key to the plan
        if (!dialect.empty() && !planned.empty() && dialect != planned)
            return Result<Json>::fail("factory.dialect_changed", "this run was planned and approved with the dialect " + planned + ", not " + dialect +
                                                                     "; leave --dialect out or plan a new folder; nothing was written or sent");
        if (!dialect.empty() && planned.empty() && replanCaps)
            return Result<Json>::fail("factory.dialect_changed", "the plan in this folder names no dialect; give --dialect at factory run or plan a new "
                                                                 "folder; nothing was written or sent");
        if (planned.empty())
            if (auto s = checkKeptDialect(runDir, dialect, false, 0); !s.ok()) return Result<Json>(s.error());
        Json again = pin;
        if (!planned.empty()) again["dialect"] = Json(planned);
        again["pilot"] = (*old)["pilot"];  // a later run keeps the planned pilot and purpose
        again["purpose"] = (*old)["purpose"];
        // MG-4574: a planned folder keeps its plan version (and so its hash rule), whatever the pool or the caller says now
        if (old->contains("plan_version")) again["plan_version"] = (*old)["plan_version"];
        else again.mutObject().erase("plan_version");
        // A later run without the hashes keeps the planned study pin; other hashes are another run (factory.mixed).
        if (old->contains("study") && protocolSha256.empty() && pinLockSha256.empty()) again["study"] = (*old)["study"];
        // MG-3690: a later plain run (factory run, rerun) keeps the planned interleave pin; another pin is another run.
        if (old->contains("interleave") && interleave.isNull()) again["interleave"] = (*old)["interleave"];
        if (old->contains("taken_from") && takenFrom.isNull()) again["taken_from"] = (*old)["taken_from"];
        // MG-3656 amendment 002: without the options the planned cap is kept; another cap is re-pinned only by factory plan.
        const Json oldCaps = old->contains("caps") ? (*old)["caps"] : Json();
        bool recap = false;
        if (caps.isNull() || caps == oldCaps) {
            if (!oldCaps.isNull()) again["caps"] = oldCaps;
        } else {
            if (!replanCaps)
                return Result<Json>::fail("factory.cap_usd", "the plan pins " + (oldCaps.isNull() ? std::string("no USD-eq cap") : "the cap " + oldCaps.dump()) +
                                                                 "; only factory plan changes it (and the consent must then approve the new plan); "
                                                                 "nothing was sent");
            recap = true;
            if (!oldCaps.isNull()) again["caps"] = oldCaps;  // everything else must still match
        }
        if ((*old)["purpose"].asString() == "study" && !old->contains("study"))
            return Result<Json>::fail("study.unpinned", "this study run was planned without a protocol and pin-lock record; it is not a study");
        if (!(*old == again) && withoutCommandLines(*old) == withoutCommandLines(again))  // MG-5375: another MidiGenesis planned it
            return Result<Json>::fail("factory.argv_mismatch", "this MidiGenesis builds other command lines than the plan in this folder has; nothing was written or sent. " +
                                                                   wayOnText(songGroups(runDir, systemNow()), (*old)["purpose"].asString() == "study"));
        if (!(*old == again))
            return Result<Json>::fail("factory.mixed", "this run folder belongs to another factory arm label or pool; runs never pool");
        if (recap) {
            Json pinned = *old;
            pinned["caps"] = caps;
            if (auto st = saveJson(p, pinned); !st.ok()) return Result<Json>(st.error());
            appendEvent(runDir, systemNow(), "caps_replanned", 0, 0, "planned", caps.dump());
            return pinned;
        }
        return *old;
    }
    std::error_code ec;
    if (fs::exists(runDir) && !fs::is_empty(runDir, ec))
        return Result<Json>::fail("factory.mixed", planLostText(runDir));
    for (std::size_t i = 0; i < cells.size(); ++i)  // FR-018: the frozen outbound bytes of every cell
    {
        if (auto s = saveText(cellDir(runDir, cells[i].number) / "request.txt", texts[i]); !s.ok()) return Result<Json>(s.error());
        if (!cells[i].system.empty())
            if (auto s = saveText(cellDir(runDir, cells[i].number) / "system.txt", cells[i].system); !s.ok()) return Result<Json>(s.error());
    }
    if (!caps.isNull()) pin["caps"] = caps;  // MG-3656 amendment 002: part of the plan consent approves
    if (!dialect.empty()) pin["dialect"] = Json(dialect);  // MG-4210: part of the plan consent approves; without it the plan is as before
    if (auto s = saveJson(p, pin); !s.ok()) return Result<Json>(s.error());
    if (auto s = saveJson(runDir / "status.json", Json(JsonObject{{"state", Json("planned")}})); !s.ok()) return Result<Json>(s.error());
    {  // MG-3771: the run id, once, for a new folder only (run.json and its plan hash are unchanged)
        const std::int64_t t = systemNow();
        std::string compact = iso(t);
        compact.erase(std::remove(compact.begin(), compact.end(), '-'), compact.end());
        compact.erase(std::remove(compact.begin(), compact.end(), ':'), compact.end());
        std::random_device rd;  // MG-5386: two folders planned in one second aren't the same run
        std::string once;
        for (int i = 0; i < 2; ++i) {
            char b[9];
            std::snprintf(b, sizeof b, "%08x", static_cast<unsigned>(rd()));
            once += b;
        }
        const Json id(JsonObject{{"schema", Json(kRunIdSchema)}, {"run_id", Json("run-" + compact + "-" + arm.label.substr(0, 12) + "-" + once)},
                                 {"created_utc", Json(iso(t))}});
        if (auto s = saveJson(runDir / kRunIdFile, id); !s.ok()) return Result<Json>(s.error());
    }
    return pin;
}

Result<Json> usdCaps(const std::string& capUsdEq, const std::string& cellWorstUsdEq) {
    using R = Result<Json>;
    if (capUsdEq.empty() != cellWorstUsdEq.empty())
        return R::fail("factory.cap_usd", "--cap-usd-eq and --cell-worst-usd-eq go together");
    if (capUsdEq.empty()) return Json();
    auto number = [](const std::string& t, double& v) {  // plain decimal: digits with at most one point
        if (t.empty() || t.size() > 20 || std::count(t.begin(), t.end(), '.') > 1 || t.front() == '.' || t.back() == '.') return false;
        if (!std::all_of(t.begin(), t.end(), [](char c) { return (c >= '0' && c <= '9') || c == '.'; })) return false;
        v = std::strtod(t.c_str(), nullptr);
        return std::isfinite(v) && v > 0 && v <= 100000;
    };
    double cap = 0, worst = 0;
    if (!number(capUsdEq, cap)) return R::fail("factory.cap_usd", "--cap-usd-eq is a decimal number above 0 and at most 100000");
    if (!number(cellWorstUsdEq, worst)) return R::fail("factory.cap_usd", "--cell-worst-usd-eq is a decimal number above 0 and at most 100000");
    if (worst > cap) return R::fail("factory.cap_usd", "--cell-worst-usd-eq is above --cap-usd-eq: not one cell could be sent");
    // through the JSON text once, so the pinned numbers compare equal with the ones read back from run.json
    auto j = Json::parse(Json(JsonObject{{"usd_eq", Json(cap)}, {"cell_worst_usd_eq", Json(worst)}}).dump());
    if (!j.ok()) return R::fail("factory.cap_usd", "the cap could not be recorded");
    return j.value();
}

Spend spendSoFar(const fs::path& runDir, double cellWorstUsdEq) {
    Spend sp;
    std::error_code ec;
    for (const auto& [cell, attempt] : startedWithoutFolder(runDir)) {  // MG-4833: sent, although its folder is gone
        (void)cell, (void)attempt;
        sp.usdEq += cellWorstUsdEq;
        ++sp.atWorst;
    }
    if (!fs::exists(runDir / "cells", ec)) return sp;
    for (const auto& c : fs::directory_iterator(runDir / "cells", ec))
        for (const auto& a : fs::directory_iterator(c.path(), ec)) {
            if (a.path().filename().string().rfind("attempt-", 0) != 0) continue;
            // a record that is missing (MG-4833) or cannot be read counts at the worst case, like an unsettled one
            const auto rec = loadJson(a.path() / "record.json");
            const Json* cost = rec && rec->contains("cost_usd_eq") ? &(*rec)["cost_usd_eq"] : nullptr;
            const bool settled = rec && (*rec)["budget"].isObject() && (*rec)["budget"]["settled"].isBool() &&
                                 (*rec)["budget"]["settled"].asBool(false);
            if (settled && cost && cost->isNumber() && std::isfinite(cost->asDouble()) && cost->asDouble() >= 0) {
                sp.usdEq += cost->asDouble();
                ++sp.atReported;
            } else {
                sp.usdEq += cellWorstUsdEq;
                ++sp.atWorst;
            }
        }
    return sp;
}

UsageEstimate usageEstimate(const fs::path& runDir, const Arm& arm) {
    UsageEstimate e;
    std::error_code ec;
    // 2026-12-25 (ruling 327, research's JPEND letter E): a song's rise is the login's rise while it ran, which holds the use of
    // every song going beside it, so it is divided by the average number of this folder's songs going while it ran.
    struct Song {
        std::int64_t start = 0, end = 0;  // end: max when the song has not ended
        std::int64_t openEnd = 0;         // a song with no end: the latest time it can still be going
        Json rec;
        bool mine = false;
    };
    std::vector<Song> songs;
    constexpr std::int64_t kGoing = std::numeric_limits<std::int64_t>::max();
    if (fs::exists(runDir / "cells", ec))
        for (const auto& c : fs::directory_iterator(runDir / "cells", ec))
            for (const auto& a : fs::directory_iterator(c.path(), ec)) {
                const auto rec = loadJson(a.path() / "record.json");
                // a refused song made no song and used nothing (a limit refusal reads the limit after it, not one song's use);
                // failed and uncertain songs may have used the model and still count (the careful side)
                if (!rec || (*rec)["state"].asString() == "refused" || !(*rec)["started_at"].isInt()) continue;
                Song sg;
                sg.start = (*rec)["started_at"].asInt();
                // a song with no end yet is going, but never longer than the arm's wall limit (MG-3668: the call and all it
                // started are ended there), so a record left "sending" by a stopped runner does not count as going for ever
                sg.end = (*rec)["ended_at"].isInt() ? (*rec)["ended_at"].asInt() : kGoing;
                if (sg.end == kGoing) {
                    sg.openEnd = sg.start + std::max(60, arm.wallLimitS);
                    // a later runner that marked it (recovery.json) ended it there (research recheck fault 3)
                    if (auto rv = loadJson(a.path() / "recovery.json"); rv && (*rv)["recovered_at"].isInt())
                        sg.openEnd = std::min(sg.openEnd, std::max(sg.start, (*rv)["recovered_at"].asInt()));
                }
                sg.mine = (*rec)["label"].asString() == arm.label;
                sg.rec = *rec;
                songs.push_back(std::move(sg));
            }
    for (const Song& sg : songs) {
        if (!sg.mine || sg.end == kGoing) continue;
        const Json& b = sg.rec["budget"];
        if (!b.isObject() || !b["settled"].isBool() || !b["settled"].asBool(false)) continue;
        const Json &before = b["usage_before"], &after = b["usage_after"];
        // MG-5323: "held" alone is no whole song: a declined or cut-off one is held too
        const bool whole = sg.rec["class"].asString() == "ok" || sg.rec["state"].asString() == "replied";
        if (whole && after.isObject() && !after["five_hour_percent"].isNumber()) ++e.fullNoFigure;
        if (sg.end <= sg.start) continue;  // a song of length 0 gives no estimate
        if (!before.isObject() || !after.isObject() || !before["read_at"].isInt() || !after["read_at"].isInt()) continue;
        // a figure is "before" only when read at or before the start and at most 300 s earlier, "after" only when read at or
        // after the end (a reading shared from before the end is not one)
        const std::int64_t beforeAt = before["read_at"].asInt(), afterAt = after["read_at"].asInt();
        if (beforeAt > sg.start || sg.start - beforeAt > kUsageBeforeMaxAgeSeconds || afterAt < sg.end) continue;
        if (!before["five_hour_percent"].isNumber() || !after["five_hour_percent"].isNumber()) continue;
        const double rise = after["five_hour_percent"].asDouble() - before["five_hour_percent"].asDouble();
        if (!(rise > 0) || !std::isfinite(rise)) continue;  // 0 or less: a reset between the two readings
        double overlap = 0;  // seconds of every song of this folder going with it, its own included
        for (const Song& o : songs) {
            const std::int64_t oEnd = o.end == kGoing ? o.openEnd : o.end;
            overlap += static_cast<double>(std::max<std::int64_t>(0, std::min(sg.end, oEnd) - std::max(sg.start, o.start)));
        }
        const double going = overlap / static_cast<double>(sg.end - sg.start);  // >= 1: its own overlap is its length
        e.fiveHour = std::max(e.fiveHour.value_or(0.0), rise / std::max(1.0, going));
        ++e.songs;
        if (whole) ++e.full;
    }
    if (e.songs > 0) e.from = "records";
    // Five-hour points. MG-5323 (ruling 531): while no song came in full, the records can hold parts of songs only, so the larger number counts.
    if (arm.usagePointsPerSong && e.full == 0 && *arm.usagePointsPerSong > e.fiveHour.value_or(0.0)) {
        e.fiveHour = *arm.usagePointsPerSong;
        e.from = "arm";
    }
    return e;
}

bool usageKnown(const UsageEstimate& e, const Arm& arm) { return arm.usagePointsPerSong || e.full > 0; }

namespace {
std::string points(double v) {
    std::ostringstream o;
    if (std::fabs(v - std::round(v)) < 0.05) o << static_cast<long long>(std::llround(v));
    else { o.setf(std::ios::fixed); o.precision(1); o << v; }
    return o.str();
}
}  // namespace

std::string withSongsSent(std::string text, int songs) {
    const std::string_view nothing = "nothing was sent";
    if (songs <= 0) return text;
    const std::string some = "no further song was sent; " + std::to_string(songs) + (songs == 1 ? " was" : " were") + " sent before";
    for (std::size_t at = text.find(nothing); at != std::string::npos; at = text.find(nothing, at + some.size()))
        text.replace(at, nothing.size(), some);
    return text;
}

HeadroomRefusal usageHeadroom(const UsageReading& r, const UsageEstimate& e, const Arm& arm, int going, int nextCell, bool mayWait) {
    // ruling 327: the five-hour window only; a song starts while the weekly figure is below 100% (decisions 338, 341)
    if (!r.fiveHourReported || !e.fiveHour) return {};
    const double figure = r.fiveHourPercent, estimate = *e.fiveHour, limit = arm.pauseLimit;
    // "about": after the division by the songs going and with whole percents one song may use more (not an upper limit)
    const std::string number = points(estimate);
    const bool single = number == "1";
    const std::string about = "about " + number + (single ? " point" : " points");
    const std::string one = about + (e.from == "arm" ? " for one song (the planned use of one song)"
                                                     : " for one song (the largest share of one song so far; other programs on this login may be in it)");
    const std::string cell = "; cell " + std::to_string(nextCell) + " was not started; this song was not sent";
    if (estimate >= limit)  // no reset can make room: paused at once, also with --wait-for-reset
        return {"paused", "factory.usage_headroom_five_hour",
                "five-hour usage " + points(figure) + "%: one song may need the whole limit " + points(limit) + "% (" + about +
                    (single ? " was" : " were") + " used while one song ran, perhaps partly by other programs); a reset does not help; make a new plan in a "
                    "new folder to go on" + cell,
                false, true};
    const int others = std::max(0, going);
    if (figure + estimate * (1.0 + others) < limit) return {};
    if (mayWait && others > 0 && figure + estimate < limit)  // fits alone: wait for one of the run's own songs to end, then look again
        return {"waiting", "", "five-hour usage " + points(figure) + "% + " + one + " fits alone but not beside " + std::to_string(others) +
                                   (others == 1 ? " song" : " songs") + " still going; cell " + std::to_string(nextCell) +
                                   " waits for one of them to end",
                true, false};
    std::string m = "five-hour usage " + points(figure) + "% + " + one;
    if (others > 0) m += ", for this song and " + std::to_string(others) + (others == 1 ? " song" : " songs") + " still going,";
    return {"paused", "factory.usage_headroom_five_hour", m + " would reach or pass the limit " + points(limit) + "%" + cell};
}

Status writeUsage(const fs::path& runDir, double fiveHour, double weekly, std::int64_t now, bool fiveHourReported, bool weeklyReported) {
    UsageReading r{fiveHourReported ? fiveHour : 0.0, weeklyReported ? weekly : 0.0, now, "entered"};
    if (auto v = validateUsageReading(r); !v.ok()) return v;
    if (!fs::exists(runDir / "run.json")) return Status::fail("factory.run", "not a factory run folder");
    Json j(JsonObject{{"five_hour_percent", fiveHourReported ? Json(fiveHour) : Json()}, {"weekly_percent", weeklyReported ? Json(weekly) : Json()},
                      {"read_at", Json(now)}, {"read_at_utc", Json(iso(now))}, {"source", Json("entered")},
                      {"sends_seen", Json(startedSends(runDir))}});
    if (!fiveHourReported) j["five_hour_reported"] = Json(false);  // MG-3770: a weekly-only reading, never 0%
    if (!weeklyReported) j["weekly_reported"] = Json(false);  // MG-3910: never sent on
    return saveJson(runDir / "usage.json", j);
}

std::string planSha256(const Json& pin) {
    if (pin.contains("plan_version") && pin["plan_version"].asInt(1) >= kPlanVersionArgv) return sha256Hex(pin.dump());
    // MG-4574: a plan without a version hashes as before MG-4574: its pinned command lines are left out of the hash and are
    // checked at each send instead (factory.argv_mismatch), so a pool recorded before keeps its plan hash and its approval.
    return sha256Hex(withoutCommandLines(pin).dump());
}


std::int64_t startedSends(const fs::path& run) {
    std::int64_t n = static_cast<std::int64_t>(startedWithoutFolder(run).size());
    std::error_code ec;
    if (!fs::exists(run / "cells")) return n;
    for (const auto& c : fs::directory_iterator(run / "cells", ec))
        for (const auto& a : fs::directory_iterator(c.path(), ec))
            if (a.path().filename().string().rfind("attempt-", 0) == 0) ++n;  // MG-4833: also one whose record is gone
    return n;
}

std::string consentStale(const Json& c, const std::string& planSha, const std::string& cliVersion, const std::string& binarySha256,
                         std::int64_t now, std::int64_t maxAgeSeconds) {
    if (c["plan_sha256"].asString() != planSha) return "plan";
    if (!cliVersion.empty() && !sameCliVersion(c["cli_version"].asString(), cliVersion)) return "cli_version";
    const std::int64_t at = c["accepted_at"].asInt(0);
    if (at <= 0 || now - at > maxAgeSeconds || at - now > 60) return "age";
    // MG-4369 FR-013: an empty or unreadable sum, on either side, is never a match: the person is asked again.
    const auto known = [](const std::string& sum) { return !sum.empty() && sum != "unknown"; };
    const std::string approved = c["binary_sha256"].asString();
    if (!known(binarySha256) || !known(approved) || approved != binarySha256) return "binary";
    return "";
}

namespace {
fs::path consentPlaceOf(const fs::path& given) { return given.empty() ? ws::resolveConsentStorePath() : given; }

// A song batch is a consent of its own kind: over Claude Code, or over the Claude API with its model.
ws::ConsentSubject batchSubject(const Json& consent, const fs::path& runDir) {
    std::error_code ec;
    const fs::path full = fs::absolute(runDir, ec);
    const std::string way = "batch " + pathToUtf8((ec ? runDir : full).lexically_normal());  // kept in memory only
    return consent["route"].asString() == "cli" ? ws::ConsentSubject::claudeCode(way) : ws::ConsentSubject::claudeApi(consent["model"].asString(), way);
}

// The note of the approval; -1: it doesn't read, so whether the approval still stands can't be known.
std::int64_t afterOf(const Json& consent) {
    const Json& a = consent["after"];
    return a.isNull() ? 0 : a.isInt() && a.asInt() >= 0 ? a.asInt() : -1;
}
}  // namespace

std::string consentTakenBack(const Json& consent, const fs::path& runDir, const fs::path& consentStore) {
    const auto view = ws::ConsentWithdrawals::at(consentPlaceOf(consentStore))->read();
    if (!view.ok()) return "withdrawals_unreadable";
    const std::int64_t after = afterOf(consent);
    switch (view.value().standing(batchSubject(consent, runDir), after, after)) {
        case ws::ConsentStanding::Counts: return "";
        case ws::ConsentStanding::TakenBack: return "withdrawn";
        case ws::ConsentStanding::InDoubt: break;
    }
    return "withdrawn_unclear";
}

std::string consentStaleText(const std::string& reason) {
    if (reason == "withdrawn") return "the approval was taken back";
    if (reason == "withdrawn_unclear") return "whether the approval was taken back can't be known, because the approval's own note or an entry of the withdrawals is missing or damaged";
    return reason;
}
// `about`: "this send" or "a send"; `after`: what comes after the approval, before "nothing was sent".
static std::string consentStaleMessage(const std::string& reason, const std::string& about, const std::string& after) {
    if (reason == "withdrawals_unreadable")  // a new approval would be refused as well
        return "the withdrawals of consents can't be read, so no approval counts. Repair access to the folder consent-withdrawals first, then run again; "
               "this song was not sent";
    return "the consent no longer covers " + about + " (" + consentStaleText(reason) + "); read the plan and approve it again with "
           "`factory consent --run DIR --plan-sha256 SHA`" + after + "; nothing was sent";
}

Result<std::string> cliConfigDir() {
    const std::string dir = platform::getEnv("CLAUDE_CONFIG_DIR").value_or("");
    if (!dir.empty() && !pathFromUtf8(dir).is_absolute())
        return Result<std::string>::fail("factory.config_dir_invalid",
                                         "CLAUDE_CONFIG_DIR is not a full path (" + dir + "); set the full path of the login's folder; nothing was sent");
    return dir;
}

std::string consentConfigDir(const fs::path& runDir) {
    auto c = loadJson(approvalFile(runDir));
    return c ? (*c)["claude_config_dir"].asString() : std::string();
}

// MG-5245 FR-020: an approval that another program holds is no missing one.
static std::optional<Json> readApproval(const fs::path& run, std::optional<Error>& held) {
    fs::path file = approvalFile(run);
    auto text = platform::readLimited(file, std::size_t{1} << 20);
    if (!text.ok() && text.error().message.find(platform::kHeldText) != std::string::npos)
        held = Error{"consent.unreadable", pathToUtf8(file.make_preferred()) + " can't be opened now, because " + std::string(platform::kHeldText) +
                                               "; nothing was sent. Start the run again when the file is free."};
    auto j = text.ok() ? Json::parse(text.value()) : Result<Json>::fail("consent.required", "");
    return j.ok() ? std::optional<Json>(j.value()) : std::nullopt;
}

std::string configDirDiffers(const Json& consent, const std::string& current) {
    // Text only: "." and ".." parts, the kind of slash and a slash at the end do not count; upper and lower case does.
    auto tidy = [](const std::string& dir) {
        if (dir.empty()) return dir;
        const fs::path p = pathFromUtf8(dir).lexically_normal();
        return pathToUtf8(p.has_filename() ? p : p.parent_path());
    };
    const std::string approved = consent["claude_config_dir"].asString();
    if (tidy(approved) == tidy(current)) return "";
    auto named = [](const std::string& dir) { return dir.empty() ? std::string("no CLAUDE_CONFIG_DIR") : "CLAUDE_CONFIG_DIR " + dir; };
    return "the plan was approved with " + named(approved) + ", but this run has " + named(current) +
           ", which can be another login; set it back, or approve the plan for this one with "
           "`factory consent --run DIR --plan-sha256 SHA`; nothing was sent";
}

Status checkConfigDir(const fs::path& runDir, const Arm& arm) {
    if (arm.route != "cli") return okStatus();
    auto dir = cliConfigDir();
    if (!dir.ok()) return Status(dir.error());
    auto c = loadJson(approvalFile(runDir));
    if (!c) return okStatus();
    const std::string why = configDirDiffers(*c, dir.value());
    return why.empty() ? okStatus() : Status::fail("factory.config_dir_changed", why);
}

Status writeConsent(const fs::path& runDir, const std::string& planSha, std::int64_t now, const std::string& binarySha256,
                    const fs::path& consentStore) {
    auto pin = loadJson(runDir / "run.json");
    if (!pin) return Status::fail("factory.run", "not a factory run folder");
    if (planSha256(*pin) != planSha)
        return Status::fail("consent.mismatch", "the sha256 is not this run's recorded plan; read the plan again");
    if (auto caps = plannedCaps(runDir, *pin); !caps.ok()) return Status(caps.error());  // MG-4833: no approval of a cap nobody can read
    const Json& arm = (*pin)["arm"];
    Json consent(JsonObject{{"label", (*pin)["label"]}, {"route", arm["route"]}, {"model", arm["model"]},
                            {"cli_version", arm["cli_version"]}, {"plan_sha256", Json(planSha)},
                            {"cells", Json(static_cast<std::int64_t>((*pin)["cells"].size()))},
                            {"binary_sha256", Json(binarySha256)},
                            {"accepted_at", Json(now)}, {"accepted_at_utc", Json(iso(now))}});
    if (pin->contains("caps")) consent["caps"] = (*pin)["caps"];  // MG-3656 amendment 002: the approved cap, in words
    if (arm["route"].asString() == "cli") {  // MG-3911: which login this approval is for (path only)
        auto dir = cliConfigDir();
        if (!dir.ok()) return Status(dir.error());
        if (!dir.value().empty()) consent["claude_config_dir"] = Json(dir.value());
    }
    // MG-4365: the last withdrawal known now; written only when there was one, so that the bytes are otherwise unchanged.
    const auto before = loadJson(approvalFile(runDir));
    const auto record = ws::ConsentWithdrawals::at(consentPlaceOf(consentStore));
    const auto note = record->noteForNewConsent(before ? afterOf(*before) : 0);
    if (!note.ok()) return Status(note.error());
    if (note.value() > 0) consent["after"] = Json(note.value());
    // MG-3909: a new consent accepts the waiting model boundaries (recorded here); without any the bytes are unchanged.
    ModelRecord models;
    JsonArray accepted;
    if (const std::string alias = arm["model_alias"].asString(); !alias.empty()) {
        models = readModelRecord(runDir, alias);
        JsonArray all = models.state["boundaries"].asArray();
        for (auto& b : all) {
            if (markHolds(b, before)) continue;
            b["accepted_at"] = Json(now);
            b["accepted_at_utc"] = Json(iso(now));
            if (models.problem.empty()) models.state["model"] = b["to"];
            accepted.push_back(b);
        }
        models.state["boundaries"] = Json(std::move(all));
        if (!accepted.empty()) consent["model_boundaries_accepted"] = Json(accepted);
        if (!models.problem.empty()) consent["model_record_rebuilt"] = Json(models.problem);
    }
    // MG-4833: the approval of a plan is also the decision to go on without the attempts whose records are lost.
    if (const Json lost = lostRecordsAccepted(runDir); lost.size() > 0) {
        consent[kLostRecordsKey] = lost;
        for (const auto& l : lost.asArray()) {
            const int cell = static_cast<int>(l["cell"].asInt()), attempt = static_cast<int>(l["attempt"].asInt());
            // Ruling 349: only this line keeps a lost log known once a new one is begun, so without it nothing is approved.
            if (!appendEvent(runDir, now, "record_lost_accepted", cell, attempt, "planned", "worst case") && cell == 0 && attempt == 1)
                return Status::fail("factory.record_unreadable", "the approval could not be written into " + pathToUtf8((runDir / "events.log").make_preferred()) +
                                                                     ", so the plan is not approved. Close other programs that may be using the file, or move it to "
                                                                     "another folder, and approve again; nothing was sent");
        }
    }
    // MG-5386: the old folder is closed for these songs before this approval exists, and looked at again at every later one.
    if (pin->contains("taken_from")) {
        const bool again = before && before->contains("taken_from") && (*before)["taken_from"] == (*pin)["taken_from"];
        const std::string first = again ? (*before)["taken_over"]["run"].asString() : std::string();
        std::error_code ec;
        if (!first.empty() && !isPlace(first, runDir) && (fs::exists(pathFromUtf8(first), ec) || ec))
            return Status::fail("factory.unsent_from", "this plan was approved in " + first + " already, and that folder is still there, so this one is a copy; this plan is not approved here. Go on in that folder");
        if (auto s = takeOver(runDir, *pin, again, now); !s.ok()) return s;
        const bool gone = !fs::exists(pathFromUtf8((*pin)["taken_from"]["run"].asString()), ec) && !ec;
        consent["taken_over"] = Json(JsonObject{{"run", Json(fullPlace(runDir))}, {"old_gone", Json(gone)}});
        consent["taken_from"] = (*pin)["taken_from"];
    }
    // MG-3909 amendment 001: the consent first. If it can't be stored, the change still waits; if only the mark can't, the consent names it.
    const fs::path file = approvalFile(runDir);
    if (auto saved = saveJson(file, consent); !saved.ok()) return saved;
    if (approvalFile(runDir) != file) {  // MG-5386: songs of this folder were taken over in this very moment; an older program must not find this
        if (auto s = moveApprovalAside(runDir); !s.ok()) return s;
        return Status::fail("consent.mismatch", "another plan took songs of this folder over in this moment, so it is not approved; approve it again");
    }
    record->rememberYes(batchSubject(consent, runDir));
    const fs::path modelFile = runDir / kModelResolvedFile;
    if (!models.problem.empty()) {  // ruling 294: the person has decided; the file that does not read is kept under another name
        // The approval is stored by now, so a failure here must not read as if nothing had happened.
        const auto halfDone = [&](std::string why) {
            constexpr std::string_view kUnchanged = "; nothing was changed";
            if (why.ends_with(kUnchanged)) why.resize(why.size() - kUnchanged.size());
            return Status::fail(kModelRecordUnsavedCode, "your approval is stored, but " + pathToUtf8(fs::path(modelFile).make_preferred()) +
                                                             " could not be made again (" + why + "). Nothing is sent while it can't be read. Close other "
                                                             "programs that use it, or move it away, and approve again");
        };
        if (auto noted = guard::recordDecision(modelFile, "rebuild_from_cells", Json(JsonObject{{"why", Json(models.problem)}}), now); !noted.ok())
            return halfDone(noted.error().message);
        if (models.there)
            if (auto aside = guard::keepAside(modelFile); !aside.ok()) return halfDone(aside.error().message);
        if (auto rebuilt = saveJson(modelFile, models.state); !rebuilt.ok()) return halfDone(rebuilt.error().message);
    } else if (!accepted.empty()) {
        (void)saveJson(modelFile, models.state);  // if this fails, the next run and the next consent read it from consent.json
    }
    for (const auto& b : accepted) appendEvent(runDir, now, "model_boundary_accepted", 0, 0, "planned", b["to"].asString());
    return okStatus();
}

Status releaseRun(const fs::path& runDir, const std::string& author, std::int64_t now) {
    auto pin = loadJson(runDir / "run.json");
    if (!pin) return Status::fail("factory.run", "not a factory run folder");
    if ((*pin)["pilot"].asInt(0) == 0) return Status::fail("factory.release", "this run has no pilot to release");
    if (author.empty() || author.size() > 120) return Status::fail("factory.release", "--author NAME (1..120 characters) is required");
    const auto before = releasedBy(runDir);
    if (before.ok() && !before.value().empty()) return Status::fail("factory.release", "the run is already released");
    if (!before.ok()) {  // MG-4833: the person releases again; the file that does not read is kept under another name
        const fs::path file = runDir / "release.json";
        if (auto s = guard::recordDecision(file, "release_again", Json(JsonObject{{"author", Json(author)}, {"why", Json(before.error().message)}}), now); !s.ok()) return s;
        if (auto aside = guard::keepAside(file); !aside.ok()) return Status(aside.error());
    }
    return saveJson(runDir / "release.json", Json(JsonObject{{"author", Json(author)}, {"actor", Json("person:" + author)}, {"released_at", Json(now)},
                                                             {"released_at_utc", Json(iso(now))}}));
}

Status setFlag(const fs::path& runDir, const std::string& name, bool on) {
    std::error_code ec;
    // MG-4852: a failure names the file with its full path; the caller tells the person.
    const fs::path file = runDir / name;
    fs::path shown = file;
    const std::string named = "the " + name + " file " + pathToUtf8(shown.make_preferred());
    if (!fs::exists(runDir / "run.json", ec))
        return Status::fail("factory.run", named + (on ? " could not be written" : " could not be removed") + " (not a factory run folder: no run.json is there)");
    if (!on) {
        fs::remove(file, ec);
        if (ec) return Status::fail("factory.mark_not_removed", named + " could not be removed (" + ec.message() + ")");
        return okStatus();
    }
    const Status s = saveText(file, "set by factory " + std::string(name == "STOP" ? "stop" : "pause") + "\n");
    if (s.ok() || s.error().code == "io.folder_flush") return okStatus();  // io.folder_flush: the file is there
    return Status::fail("factory.mark_not_written", named + " could not be written (" + s.error().message + ")");
}

// MG-3386: a reply that could not be stored is kept in the record (MG-3930); its absent file is not a lost reply.
static bool replyFileUnsaved(const Json& record) {
    for (const auto& u : record["unsaved"].asArray())
        if (u["file"].asString() == "reply.txt") return true;
    return false;
}

static std::string lostRecordAction(const fs::path& attemptFolder) {
    return "the record of this song is missing or can't be read, so it is not sent again in this plan; " + lookFirstText(attemptFolder) +
           ". If not, check the account for this song, then make a new plan for it if you still need it";
}

Result<std::vector<CellState>> cellStates(const fs::path& runDir, bool runnerLive, bool checkReplies) {
    auto pin = loadJson(runDir / "run.json");
    if (!pin) return Result<std::vector<CellState>>::fail("factory.run", "not a factory run folder");
    std::vector<CellState> out;
    std::vector<int> numbers;
    for (const auto& c : (*pin)["cells"].asArray()) numbers.push_back(static_cast<int>(c["number"].asInt()));
    const std::vector<int> attempts = lastStartedAttempts(runDir, numbers);
    const Json arm = (*pin)["arm"];
    for (const auto& c : (*pin)["cells"].asArray()) {
        CellState s;
        s.number = numbers[out.size()];
        s.title = c["title"].asString();
        s.attempt = attempts[out.size()];
        s.state = "pending";
        if (s.attempt > 0) {
            auto r = loadJson(attemptDir(runDir, s.number, s.attempt) / "record.json");
            const bool lost = r && !recordProblem(*r).empty();  // MG-4833
            if (r && !outcomeProblem(*r).empty()) r.reset();  // it doesn't say how the song ended: treated like no record
            s.state = r ? (*r)["state"].asString() : "sending";
            s.code = r ? (*r)["code"].asString() : "";
            s.cls = r ? (*r)["class"].asString() : "";
            s.nextAction = r ? (*r)["next_action"].asString() : "";
            s.safetyStop = r && (*r)["safety_stop"].isObject();  // MG-4119
            if (r && (*r)["repeats"].isObject()) {  // MG-4369
                s.repeats = (*r)["repeats"];
                s.repeatsNote = cliRepeatsSentence(cliRepeatLinesFromJson(s.repeats));
            }
            // MG-1373: of a record that never ended, the joined part is beside its receipt
            const Json joined = !r ? Json() : s.state == "sending" ? withAcceptedJoin(attemptDir(runDir, s.number, s.attempt), *r)["joined"] : (*r)["joined"];
            if (joined["seams"].isArray())  // MG-4182: its own group
                for (const auto& seam : joined["seams"].asArray()) s.insideLine = s.insideLine || seam["kind"].asString() == "inside_line";
            s.barRuleVersion = joined["bar_rule_version"].asInt();  // as the record says, never today's number
            if (r && joined["resolved"].asBool(false) && joined["seams"].size() > 0)  // MG-4250 FR-014
                s.joinNotAccepted = withAcceptedJoin(attemptDir(runDir, s.number, s.attempt), *r)["joined"]["accepted_by"].asString().empty();
            const bool recovered = fs::exists(attemptDir(runDir, s.number, s.attempt) / "recovery.json");
            std::error_code gone;
            const bool folder = fs::exists(attemptDir(runDir, s.number, s.attempt), gone);  // MG-4833: no folder, so no runner is at it
            if (s.state == "sending" && runnerLive && !recovered && folder) {  // MG-3772: a live runner is sending it now
                s.cls = "live";
                s.code.clear();
                s.nextAction = "the live runner is sending this cell; wait for its outcome (do not rerun)";
                out.push_back(s);
                continue;
            }
            if (s.state == "sending") {
                s.cls = "uncertain";
                s.notSentAgain = !r;
                // MG-4885: the kept reply files first, then the rerun and its cost (a recovery note's own words replace it below).
                const fs::path at = attemptDir(runDir, s.number, s.attempt);
                std::error_code none;  // FR-007: the same receipt check as the recovery, so status and the note agree
                const bool unmatched = r && fs::exists(at / kReplyReceiptFile, none) && !replyReceiptMismatch(runDir, s.number, s.attempt, *r).empty();
                s.nextAction = r ? uncertainNextAction(s.number, keptReplyFiles(at), unmatched) : lostRecordAction(at);  // MG-4833: without a record no rerun
            }
            if (s.state == "sending") s.state = "uncertain";
            // MG-3675 FR-005: a recovery is a separate file; it is the attempt's outcome when the record never ended.
            // MG-1373 amendment 001: the reply that it kept is checked against its sha256 (the record never got one).
            std::string replySha = r ? (*r)["reply_sha256"].asString() : std::string();
            if (auto v = loadJson(attemptDir(runDir, s.number, s.attempt) / "recovery.json"); v && r && (*r)["state"].asString() == "sending") {
                s.state = (*v)["state"].asString("uncertain");
                s.cls = (*v)["class"].asString("uncertain");
                s.code = (*v)["code"].asString();
                s.nextAction = (*v)["next_action"].asString();
                if (s.code == "factory.recovered_from_disk") replySha = (*v)["reply_sha256"].asString();
            }
            // MG-3386: a reply on record whose file is gone or changed is incomplete (after the rules above; reads only).
            if (checkReplies && r && (s.state == "replied" || s.state == "held") && !replySha.empty() && !replyFileUnsaved(*r)) {
                const fs::path reply = attemptDir(runDir, s.number, s.attempt) / "reply.txt";
                std::error_code none;
                const bool present = fs::exists(reply, none);
                const auto bytes = present ? platform::readLimited(reply, std::size_t{64} << 20) : Result<std::string>::fail("absent", "");
                const bool same = bytes.ok() && sha256Hex(bytes.value()) == replySha;
                if (!same) {
                    const std::string rerun = "; factory rerun --cell " + std::to_string(s.number) + " makes a new attempt";
                    s.state = "incomplete";
                    s.cls = "incomplete";
                    s.code = present ? "factory.reply_differs" : "factory.reply_missing";
                    s.nextAction = present ? (bytes.ok() ? "the reply file was changed" + rerun
                                                         : "the reply file was changed" + rerun + " (it cannot be read: " + bytes.error().message + ")")
                                           : "the reply file is missing" + rerun;
                }
            }
            if (lost && (s.state == "uncertain" || s.state == "failed" || s.state == "refused" || s.state == "incomplete")) {  // no rerun is offered
                s.notSentAgain = true;
                s.nextAction = lostRecordAction(attemptDir(runDir, s.number, s.attempt));
            }
            if (r && !s.notSentAgain && s.state != "incomplete") s.usageLimit = usageLimitOf(attemptDir(runDir, s.number, s.attempt), *r, arm);  // MG-4745
        }
        out.push_back(s);
    }
    // MG-4745: the advice is written when it is shown, so it fits the time of day and older records too.
    const bool othersWait = std::any_of(out.begin(), out.end(), [](const CellState& s) { return s.attempt == 0; });
    for (CellState& s : out)
        if (s.usageLimit) s.nextAction = limitAdvice(*s.usageLimit, othersWait, systemNow());
    return out;
}

// MG-4200: the attempts (cell, attempt) whose last word in events.log is that nothing has come. An unreadable log names none.
static std::set<std::pair<int, int>> silentSends(const fs::path& runDir) {
    std::set<std::pair<int, int>> silent;
    const auto log = platform::readLimited(runDir / "events.log", std::size_t{64} << 20);
    if (!log.ok()) return silent;
    std::istringstream lines(log.value());
    for (std::string line; std::getline(lines, line);) {
        std::istringstream row(line);
        std::string time, kind, cell, attempt;
        if (!std::getline(row, time, '\t') || !std::getline(row, kind, '\t') || !std::getline(row, cell, '\t') || !std::getline(row, attempt, '\t')) continue;
        const std::pair<int, int> key{std::atoi(cell.c_str()), std::atoi(attempt.c_str())};
        if (kind == "no_output") silent.insert(key);
        if (kind == "first_output") silent.erase(key);
    }
    return silent;
}

// MG-4409, MG-5423: why a rerun of this song needs the person's yes, or no try (0) when it doesn't.
struct SecondPayment {
    int attempt = 0;             // the song's last try
    std::string state;           // of that try
    std::string event;           // events.log, once the yes was used
    Status refusal = okStatus();
};

static SecondPayment secondPayment(const fs::path& runDir, int cell, bool runnerLive) {
    const auto states = cellStates(runDir, runnerLive);
    if (!states.ok()) return {};  // no run folder: the plan check refuses it
    for (const auto& s : states.value()) {
        if (s.number != cell || s.attempt <= 0) continue;
        const bool paidPart = limitNeedsYes(s);
        if ((!paidPart && !endNotKnown(s)) || !storedReply(runDir, cell).empty()) return {};
        if (paidPart)
            return {s.attempt, s.state, "paid_part_accepted",
                    Status::fail("factory.rerun_paid_part", paidPartMessage(*s.usageLimit, cell, attemptDir({}, cell, s.attempt).generic_string()))};
        return {s.attempt, s.state, "uncertain_accepted",
                Status::fail("factory.rerun_uncertain", "the last send of cell " + std::to_string(cell) +
                                                            " has no known end; the song may already have been paid for (or counted against "
                                                            "your allowance). Nothing was sent now. Check the account first.")};
    }
    return {};
}

Status checkSecondPayment(const fs::path& runDir, int cell, std::int64_t now, const Liveness& live) {
    const bool runnerLive = runnerAlive(runDir, now == 0 ? systemNow() : now, live).value_or(false);
    return secondPayment(runDir, cell, runnerLive).refusal;
}

Result<Json> runStatus(const fs::path& runDir, std::int64_t now, const Liveness& live) {
    if (now == 0) now = systemNow();
    const bool runnerLive = runnerAlive(runDir, now, live).value_or(false);
    auto states = cellStates(runDir, runnerLive);
    if (!states.ok()) return Result<Json>(states.error());
    Json st = loadJson(runDir / "status.json").value_or(Json::object());
    JsonArray cells;
    std::map<std::string, int> counts;
    std::optional<std::set<std::pair<int, int>>> silent;  // MG-4200: read once, and only when a send is running
    for (const auto& s : states.value()) {
        ++counts[s.cls == "safety_stop" ? std::string("refused") : s.state];  // MG-4119 FR-013
        if (s.safetyStop) ++counts["safety_stopped"];  // research 2026-12-22: every such cell counts as stopped once
        if (s.insideLine) ++counts["joined_inside_line"];  // MG-4182: listened to first, as its own group
        Json line(JsonObject{{"number", Json(s.number)}, {"title", Json(s.title)}, {"attempt", Json(s.attempt)},
                             {"state", Json(s.state)}, {"code", Json(s.code)}, {"class", Json(s.cls)},
                             {"next_action", Json(s.nextAction)}});
        if (s.repeats.isObject()) line["repeats"] = s.repeats;  // MG-4369: whenever measured
        if (!s.repeatsNote.empty()) line["repeats_note"] = Json(s.repeatsNote);
        if (s.usageLimit && !s.usageLimit->recordedAs.empty()) {  // MG-4745: an older record of a usage limit is named, never rewritten
            line["note"] = Json(usageLimitNote(*s.usageLimit, s.number));
            line["limit_recorded_as"] = Json(s.usageLimit->recordedAs);
        } else if (s.cls == "safety_stop") line["note"] = Json("stopped by Claude's safety check");
        else if (s.cls == "safety_retried") line["note"] = Json("answered on Claude Code's own second try after Claude's safety check; waits for a person");
        else if (s.safetyStop) line["note"] = Json("answered after Claude's safety check stopped it once (its own group in comparisons)");
        else if (s.attempt > 0)  // MG-4119 FR-010: an older record of a safety stop is named, never rewritten
            if (const std::string old = safetyStopOf(runDir, s.number); !old.empty())
                line["note"] = Json("cell " + std::to_string(s.number) + ": a safety stop recorded under an older name (" + old + ")");
        if (s.barRuleVersion > 0) line["bar_rule_version"] = Json(s.barRuleVersion);  // MG-4250 FR-016
        if (s.cls == "live") {  // MG-4200: a running send that has written nothing yet
            if (!silent) silent = silentSends(runDir);
            const auto rec = loadJson(attemptDir(runDir, s.number, s.attempt) / "record.json");
            const std::int64_t seconds = rec ? now - (*rec)["started_at"].asInt(now) : 0;
            // Both must say it: the entry, and the stored answer without a byte. When only the later entry could not be written, the song shows.
            std::error_code none;
            const auto stored = fs::file_size(attemptDir(runDir, s.number, s.attempt) / "stream.jsonl", none);
            if (silent->count({s.number, s.attempt}) && seconds >= kNoOutputSeconds && (none || stored == 0)) {
                line["no_output_seconds"] = Json(seconds);
                line["note"] = Json("no output for " + std::to_string(seconds / 60) +
                                    " min since the start; the request may have gone out; nothing is sent again by itself");
            }
        }
        cells.push_back(std::move(line));
    }
    JsonObject c;
    for (const auto& [k, v] : counts) c[k] = Json(v);
    st["cells"] = Json(cells);
    st["counts"] = Json(c);
    st["runner_live"] = Json(runnerLive);
    st["pause_file"] = Json(fs::exists(runDir / "PAUSE"));
    st["stop_file"] = Json(fs::exists(runDir / "STOP"));
    if (auto done = completion(runDir); done.ok())
        st["completion"] = Json(JsonObject{{"delivered", Json(done.value().delivered)},
                                           {"joined_not_accepted", Json(done.value().joinedNotAccepted)}, {"cells", Json(done.value().cells)},
                                           {"percent", Json(done.value().percent)}, {"attended", Json(done.value().attended)},
                                           {"target_percent", Json(done.value().target)}, {"met", Json(done.value().met)}});
    return st;
}

Result<RunResult> runFactory(const Arm& arm, const std::vector<Cell>& cells, const std::string& poolSha256,
                             const RouteResolver& resolve, const RunOptions& opt) {
    using R = Result<RunResult>;
    if (const auto mine = onlyPlanned(opt.runDir, cells, opt.takenFrom); mine.size() != cells.size())  // MG-5386
        return mine.empty() ? R::fail("factory.mixed", "this run folder's plan holds no song of this song list; nothing was sent") : runFactory(arm, mine, poolSha256, resolve, opt);
    if (opt.jobs < 1 || opt.jobs > kMaxJobs) return R::fail("factory.jobs", "jobs is 1..16");
    if (opt.capCells && *opt.capCells < 1) return R::fail("factory.cap", "--cap-cells is at least 1");
    const auto now = opt.clock ? opt.clock : std::function<std::int64_t()>(systemNow);
    const fs::path& run = opt.runDir;
    auto pin = planRun(arm, cells, poolSha256, run, opt.pilot, opt.purpose, opt.poolSchema, opt.protocolSha256, opt.pinLockSha256,
                       opt.interleave, opt.caps, opt.replanCaps, opt.purposeGiven, opt.planDialect, opt.planVersion, opt.takenFrom);
    if (!pin.ok()) {
        if (pin.error().code == "factory.plan_without_argv") {  // MG-4574: a pause (exit 4), as consent.stale; nothing starts
            RunResult res;
            res.state = "paused";
            res.code = pin.error().code;
            res.message = pin.error().message;
            res.exitCode = 4;
            return res;
        }
        return R(pin.error());
    }
    const std::string dialect = runDialect(pin.value(), opt);  // MG-4210
    // MG-3690: the order stamp of each cell of an interleaved run (first attempts and reruns alike).
    std::map<int, Json> orderStamp;
    if (pin.value().contains("interleave")) {
        const Json& il = pin.value()["interleave"];
        for (const auto& p : il["positions"].asArray())
            orderStamp[static_cast<int>(p["cell"].asInt())] =
                Json(JsonObject{{"seed", il["order_seed"]}, {"position", p["position"]}, {"order_sha256", il["order_sha256"]}});
    }
    // FR-018: the frozen bytes per cell, and a sheet's frozen system text (MG-3654 amendment 006). planRun compared these texts of the
    // song list with the sums in the plan. MG-4833: so a missing file does not stop the plan or the songs that are not sent now.
    std::map<int, std::string> texts, systems;
    for (const auto& c : cells) {
        auto t = cellRequestText(c);
        if (!t.ok()) return R(t.error());
        texts[c.number] = t.value();
        if (!c.system.empty()) systems[c.number] = c.system;
    }
    std::vector<std::pair<fs::path, std::string>> missingTexts;  // written again after the approval, before the song is sent
    const auto frozen = [&](int n) -> Status {
        const auto same = [&](const char* name, const std::string& planned) -> Status {
            const fs::path file = cellDir(run, n) / name;
            const guard::Look look = guard::look(file, std::size_t{1} << 20);
            if (look.state == guard::State::Never) missingTexts.emplace_back(file, planned);
            else if (!look.usable() || look.text != planned)
                return Status::fail("factory.request_changed",
                                    "cell " + std::to_string(n) + ": the planned request " + pathToUtf8(fs::path(file).make_preferred()) +
                                        (look.usable() ? " was changed" : " can't be read (" + look.reason + ")") +
                                        ", so this batch can't go on. Put back a copy of the file, or make a new plan in a new folder for the songs "
                                        "you still need; nothing was sent");
            return okStatus();
        };
        if (auto s = same("request.txt", texts.at(n)); !s.ok()) return s;
        const auto system = systems.find(n);
        return system == systems.end() ? okStatus() : same("system.txt", system->second);
    };
    const int pilot = static_cast<int>(pin.value()["pilot"].asInt(0));
    RunResult res;
    res.cell1Text = texts.begin()->second;
    if (const auto s1 = systems.find(texts.begin()->first); s1 != systems.end()) res.cell1System = s1->second;  // MG-3719
    res.planSha256 = planSha256(pin.value());
    if (opt.dryRun) {  // FR-012: no route, no program, no connection
        res.state = "planned";
        return res;
    }
    // MG-4833: a file that guards money or an approval and does not read stops the run here, before any program and any send.
    const auto caps = plannedCaps(run, pin.value());
    if (!caps.ok()) return R(caps.error());
    const double usdCap = caps.value().capUsdEq, usdWorst = caps.value().cellWorstUsdEq;
    const auto released = pilot > 0 ? releasedBy(run) : Result<std::string>(std::string());
    if (!released.ok()) return R(released.error());
    const bool held = pilot > 0 && released.value().empty();
    // What a live runner is just writing is not lost: then this start is one too many, and nothing is asked.
    const auto lostOrBusy = [&](const Error& lost) {
        const Status busy = runnerBusy(run, now(), opt.liveness);
        return R(busy.ok() ? lost : busy.error());
    };
    // MG-4119: a request that Claude's safety check stopped is never sent again unchanged (before consent and any program).
    const auto safetyStop = opt.rerunCell ? knownSafetyStop(run, *opt.rerunCell) : Result<std::string>(std::string());
    if (!safetyStop.ok()) return lostOrBusy(safetyStop.error());
    if (opt.rerunCell && safetyStop.value().empty() && startsUnknown(run)) {  // the unnamed start may be a later attempt of this song
        fs::path log = run / "events.log";
        return lostOrBusy({"factory.safety_stop_unknown",
                           "cell " + std::to_string(*opt.rerunCell) + ": the list of the started songs " + pathToUtf8(log.make_preferred()) +
                               " is missing, damaged or can't be read, so it is not known whether this song was sent once more and Claude's safety check stopped "
                               "it. No song is sent again in this plan. Put back a copy of the file, or check the account and make a new plan for the songs "
                               "you still need; nothing was sent"});
    }
    // An approval says that the run goes on without a lost record, never that its song may be sent again.
    if (opt.rerunCell && safetyStop.value().empty())
        for (const LostRecord& l : lostRecords(run))
            if (l.cell == *opt.rerunCell || (l.cell == 0 && l.attempt == 0))  // 0, 0: no song's folder can be seen
                return lostOrBusy({"factory.safety_stop_unknown",
                                   "cell " + std::to_string(*opt.rerunCell) + ": " + l.sentence +
                                       ", so it is not known whether Claude's safety check stopped this song. It is not sent again in this plan. " +
                                       (l.attempt > 0 ? "L" + lookFirstText(l.file.parent_path()).substr(1) + ". If not, put" : std::string("Put")) +
                                       " back a copy of the file, or check the account for this song and then make a new plan for it, with the brief "
                                       "written differently; nothing was sent"});
    if (auto s = checkRecords(run, res.planSha256); !s.ok()) return lostOrBusy(s.error());
    if (!safetyStop.value().empty())
        return R::fail("factory.safety_stop_unchanged", "cell " + std::to_string(*opt.rerunCell) +
                                                            " was stopped by Claude's safety check; it is not sent again unchanged. Write the brief "
                                                            "differently in a new plan (a new run folder), or leave the song out.");
    // MG-4409, MG-5423: a song that may already have been paid for, or a part of it, is sent again only with the person's yes (before any program starts).
    if (opt.rerunCell && !opt.acceptUncertain)
        if (auto s = checkSecondPayment(run, *opt.rerunCell, now(), opt.liveness); !s.ok()) return R(s.error());
    // The songs that this run may send. MG-5245 FR-015: a log or a folder that can't be read since the check above is no answer: then the
    // run isn't started. What a person has accepted as lost stays "started".
    const auto toSend = [&]() -> Result<std::vector<const Cell*>> {
        for (bool again = false;; again = true) {
            std::vector<const Cell*> out;
            bool sure = true;
            for (std::size_t i = 0; i < cells.size() && (sure || again); ++i) {
                const Cell& c = cells[i];
                if (opt.rerunCell ? c.number != *opt.rerunCell
                                  : (held && static_cast<int>(i) >= pilot) || (opt.onlyCell && c.number != *opt.onlyCell))
                    continue;
                const AttemptsSeen seen = opt.rerunCell ? AttemptsSeen{} : attemptsSeen(run, c.number);
                if (!seen.sure) sure = false;
                else if (seen.last == 0) out.push_back(&c);
            }
            if (sure || again) return out;
            if (auto s = checkRecords(run, res.planSha256); !s.ok()) return s.error();
        }
    };
    const auto first = toSend();
    if (!first.ok()) return lostOrBusy(first.error());
    std::vector<int> firstSongs;  // MG-5386: none of them may be in another plan, now and right before each start
    for (const Cell* c : first.value()) firstSongs.push_back(c->number);
    if (auto s = checkTakenOver(run, firstSongs); !s.ok()) return R(s.error());
    if (pin.value().contains("taken_from")) {  // on every route: the approval proves that the old folder doesn't send these songs any more
        std::optional<Error> inUse;
        const auto yes = readApproval(run, inUse);
        if (inUse) return R(*inUse);
        if (!yes || !yes->contains("taken_from") || !((*yes)["taken_from"] == pin.value()["taken_from"]))
            return R::fail("consent.required", "this plan took songs over from " + pin.value()["taken_from"]["run"].asString() +
                                                   ", so it needs your approval first: `factory consent --run DIR --plan-sha256 SHA`; nothing was sent");
        if (auto s = checkTakeOverStands(run, firstSongs); !s.ok()) return R(s.error());
    }
    for (const Cell* c : first.value())  // MG-4833: only now, and only for these songs
        if (auto s = frozen(c->number); !s.ok()) return R(s.error());
    // MG-3911: before any program starts (the CLI's version check included): never another login silently.
    if (auto s = checkConfigDir(run, arm); !s.ok()) return R(s.error());
    const std::string configDir = arm.route == "cli" ? cliConfigDir().value() : std::string();
    auto route = resolve(arm, run);
    if (!route.ok()) return R(route.error());
    Route& rt = *route.value();
    // MG-3681 follow-up (route fallback): a real route other than the arm's never serves the arm's cells; nothing is sent.
    if (!rt.isMock() && rt.name() != arm.route)
        return R::fail("factory.route_mismatch", "the arm names route " + arm.route + " but the host resolved route " + rt.name() +
                                                     "; a fallback route is never used for the arm's cells; nothing was sent");
    if (rt.usesSubscriptionGuard()) {  // FR-014
        std::optional<Error> inUse;
        const auto consent = readApproval(run, inUse);
        if (inUse) return R(*inUse);
        if (!consent)  // owner decision 201: the plan once; staleness is checked before each send (MG-3675 FR-003)
            return R::fail("consent.required",
                           "read the plan (every cell's brief and request hash, the arm, N and the pilot) and approve it with "
                           "`factory consent --run DIR --plan-sha256 SHA`; nothing was sent");
    }
    // The work: one rerun cell, or every cell with no attempt yet (FR-003, FR-006, FR-007).
    // MG-3669: one runner per folder; a dead runner's unanswered send becomes uncertain (never resent).
    // MG-3675: each take raises the ownership epoch; the owner token is checked before each send, heartbeat and removal.
    std::string owner;
    // MG-5245 FR-018: a moment on two clocks. Its age is the longer one: the first clock can be set back, the second one may stop in standby.
    struct Moment {
        std::int64_t wall, steady;
    };
    const auto moment = [&] {
        using namespace std::chrono;
        return Moment{now(), opt.steadyClock ? opt.steadyClock() : duration_cast<seconds>(steady_clock::now().time_since_epoch()).count()};
    };
    const auto ageOf = [&](const Moment& then) {
        const Moment t = moment();
        return std::max(t.wall - then.wall, t.steady - then.steady);
    };
    std::mutex lockMutex;       // guards the next three; taken last and never while a file is waited for
    Moment renewed = moment();  // the last renewal that succeeded
    std::optional<Error> lockFailure;    // why the latest try to renew or to read the lock failed
    bool lockGivenUp = false;            // a try failed that began after more than kTakeoverSeconds
    auto taken = takeRunnerLock(run, renewed.wall, opt.liveness, &owner);
    if (!taken.ok()) return R(taken.error());
    std::atomic<bool> superseded{false};
    struct Unlock {
        const fs::path& run;
        const std::string& owner;
        ~Unlock() { releaseRunnerLock(run, owner); }  // removes only a lock that still names this owner
    } unlock{run, owner};
    const std::string epoch = std::to_string(taken.value()["epoch"].asInt());
    appendEvent(run, now(), "runner_start", 0, 0, "running", "epoch " + epoch);
    if (!taken.value()["reason"].asString().empty())
        appendEvent(run, now(), "takeover", 0, 0, taken.value()["reason"].asString(),
                    "old pid " + std::to_string(taken.value()["old_pid"].asInt()) + " old epoch " +
                        std::to_string(taken.value()["old_epoch"].asInt()) + " new epoch " + epoch);
    (void)recoverSending(run, now());
    // MG-1373 amendment 002: the paid reply of this song is here, so the person hears that before anything is sent and paid again. After
    // the recovery above: the song commands can use the reply at once.
    if (opt.rerunCell && !opt.payAgain)
        if (fs::path stored = storedReply(run, *opt.rerunCell); !stored.empty()) {
            (void)writeStatusTsv(run);
            return R::fail("factory.reply_stored", "cell " + std::to_string(*opt.rerunCell) + ": the answer to this song is already stored in " +
                                                       pathToUtf8(stored.make_preferred()) +
                                                       ". The song's record was not finished; the answer was checked and kept. Nothing was sent.");
        }
    // MG-4409: once more under the lock: another runner may have died after the first look and left this song without an end.
    const SecondPayment second = opt.rerunCell ? secondPayment(run, *opt.rerunCell, false) : SecondPayment{};
    if (second.attempt > 0 && !opt.acceptUncertain) {
        (void)writeStatusTsv(run);
        return R(second.refusal.error());
    }
    (void)saveJson(run / "status.json", Json(JsonObject{{"state", Json("running")}, {"started_at", Json(now())}, {"attended", Json(opt.attended)}}));
    (void)writeStatusTsv(run, true);
    std::mutex beatMutex;
    std::condition_variable beatCv;
    bool beatStop = false;
    std::mutex owedMutex;
    std::vector<std::function<bool()>> owed;  // MG-4200: "first_output" entries that could not be written; tried again at every heartbeat
    std::mutex renewing;  // one renewal at a time
    const auto renew = [&](bool behindAnother = true) -> bool {  // MG-5245: a failure is no takeover; only another name in the lock is one
        std::unique_lock<std::mutex> one(renewing, std::defer_lock);
        if (behindAnother) one.lock();
        else if (!one.try_lock()) return false;  // the heartbeat is trying just now
        const Moment began = moment();
        std::int64_t age = 0;
        {
            std::lock_guard<std::mutex> g(lockMutex);
            age = ageOf(renewed);
        }
        const Status s = heartbeatRunnerLock(run, began.wall, owner, age);
        std::lock_guard<std::mutex> g(lockMutex);
        if (s.ok()) {
            renewed = began;
            lockFailure.reset();
            lockGivenUp = false;
            return true;
        }
        if (s.error().code == "factory.runner_superseded") superseded = true;
        lockFailure = s.error();
        lockGivenUp = lockGivenUp || age > kTakeoverSeconds;
        return false;
    };
    std::thread beat([&] {
        std::unique_lock<std::mutex> lk(beatMutex);
        const int usual = std::max(1, opt.heartbeatSeconds);
        int pause = usual;
        while (!beatCv.wait_for(lk, std::chrono::seconds(pause), [&] { return beatStop; })) {
            const bool ok = !superseded && renew();
            if (superseded) break;  // FR-002: never rewrite another's lock
            pause = ok ? usual : std::min(5, usual);  // MG-5245 FR-010
            if (ok) (void)writeStatusTsv(run, true);
            std::lock_guard<std::mutex> lock(owedMutex);
            owed.erase(std::remove_if(owed.begin(), owed.end(), [](const auto& write) { return write(); }), owed.end());
        }
    });
    struct StopBeat {
        std::mutex& m;
        std::condition_variable& cv;
        bool& stop;
        std::thread& t;
        ~StopBeat() {
            { std::lock_guard<std::mutex> g(m); stop = true; }
            cv.notify_all();
            if (t.joinable()) t.join();
        }
    } stopBeat{beatMutex, beatCv, beatStop, beat};

    std::vector<const Cell*> work;
    if (opt.rerunCell) {
        auto it = std::find_if(cells.begin(), cells.end(), [&](const Cell& c) { return c.number == *opt.rerunCell; });
        if (it == cells.end()) return R::fail("factory.rerun", "no cell " + std::to_string(*opt.rerunCell) + " in this run");
        if (lastAttempt(run, it->number) == 0) return R::fail("factory.rerun", "cell " + std::to_string(it->number) + " has no attempt yet; use run");
    }
    auto songs = toSend();  // once more: another runner may have started some of them before this one had the lock
    if (!songs.ok()) return R(songs.error());
    work = std::move(songs).take();
    if (opt.faultsOnly) work.clear();
    std::vector<int> workSongs;  // MG-5386: this list, not the one from before the lock
    for (const Cell* c : work) workSongs.push_back(c->number);
    for (const auto& [file, text] : missingTexts)  // MG-4833: the person approved these bytes; the song's folder names them again
        if (auto s = saveText(file, text); !s.ok()) return R(s.error());
    if (!work.empty() && !pin.value().contains("dialect"))  // MG-4210 FR-010: with the lock held, so of two runs only one can keep its dialect
        if (auto s = checkKeptDialect(run, opt.planDialect, true, now()); !s.ok()) return R(s.error());

    // MG-5245 FR-015: the last attempt of a song that this run knows of (0 when it isn't here). With another one on the disk the song is not
    // this run's, whatever the lock says. Under m, once the songs are going.
    std::map<int, int> knownAttempt;
    bool attemptsTold = true;  // false: a rerun whose earlier attempts can't be told; then only the folder decides
    if (opt.rerunCell) {
        knownAttempt[*opt.rerunCell] = lastAttempt(run, *opt.rerunCell);
        attemptsTold = attemptsSeen(run, *opt.rerunCell).sure;
    }
    std::mutex m;
    std::size_t next = 0;
    std::string halt, haltCode, haltMessage;
    bool argvChanged = false;  // MG-5375: a song was refused because its command line isn't the planned one
    std::string gateMessage;  // MG-4810: the reason why no next song starts; the songs sent before are put in when the last one has ended
    // MG-4562: an ended song has found a reason to stop the run. Set before that song waits for m, which another job may hold through a slow
    // usage reading; the song then sets halt under m. Only lastLook() asks it, for a song that is booked and not yet started: a song
    // that is not booked waits until no song is being closed (MG-5223, below) and then sees the halt.
    std::atomic<bool> stopComing{false};
    const auto tellStop = [&](const std::string& why) {
        stopComing = true;
        if (opt.onStopComing) opt.onStopComing(why);
    };
    std::string alsoShowed;  // MG-5006: what other songs showed after the run had stopped
    std::string gateAlso;    // the part of it that belongs behind gateMessage
    // MG-5006: the program ended between such an answer and the stop. The run stops for it now, with the message of the live stop and before
    // the first send. The runner_end line at the end says that it was told, so the next start goes on. A file that can't be used for that is named.
    for (const BatchFault& f : untoldFaults(run)) {
        if (halt.empty()) {
            halt = "stopped"; haltCode = batchFaultRunCode(f.code);
            haltMessage = batchFaultMessage(f);
        } else {
            haltMessage += alsoShowedText(haltMessage, f.cell, f.found);
            if (!f.untoldFile.empty() && haltMessage.find(f.untoldFile) == std::string::npos) haltMessage += stopRepeatsText(f.untoldFile);
        }
    }
    int going = 0;  // MG-4573: sends started by this runner and not yet ended (under m)
    std::int64_t lastEnded = 0;  // MG-4573 (ruling 356): the end of this runner's last song that really ended (under m)
    // MG-4573 (ruling 327), MG-5323: a job that waits for one of this run's songs looks again after each end. The number of songs going can't
    // tell it: the job whose song has ended takes the next song at once, and the number is the same again.
    int endings = 0;  // the songs of this runner that have ended (under m)
    int ownWaitSaid = 0;  // MG-4573: the cell whose wait for an own song was printed last (under m)
    int aloneWaitSaid = 0;  // MG-5323: the cell whose wait for the first song was said, 0: none (under m)
    const auto aloneWaitIsOver = [&] {  // under m
        if (std::exchange(aloneWaitSaid, 0) != 0 && opt.onWaiting) opt.onWaiting("");
    };
    // MG-5223: the songs whose reply has come and whose record and stops are not all there yet. While there is one, no song starts:
    // only then is it known whether the run goes on. closingMutex is taken last and for one step only (m may be held, never the other
    // way round); a number is taken out only under m, so a job that waits on `closed` misses no signal.
    std::set<int> closing;
    std::mutex closingMutex;
    std::condition_variable closed;
    auto firstClosing = [&] {  // the lowest number, 0: none
        std::lock_guard<std::mutex> lock(closingMutex);
        return closing.empty() ? 0 : *closing.begin();
    };
    res.errorKey = opt.lastErrorKey;  // MG-4047
    // MG-3910 (with waitForReset only): what the run waits for (a limit's code, or factory.usage_unknown while the figures are
    // missing; "" no wait) and the last figures, when there are any.
    std::string waitCause;
    std::optional<UsageReading> limitReading;
    auto shouldWait = [&] { return halt == "paused" && !waitCause.empty() && haltCode == waitCause; };
    std::int64_t askAgainAt = 0;  // the time the reader named for its next read (0: none)
    auto figuresMissing = [&](const std::optional<UsageReading>& r) {
        const std::string note = r ? r->failureNote : std::string();
        askAgainAt = r ? r->askAgainAt : 0;
        limitReading.reset();
        halt = "paused"; haltCode = waitCause = "factory.usage_unknown";
        haltMessage = "the usage figures are missing" + (note.empty() ? std::string() : " (" + note + ")");
    };
    auto reachLimit = [&](const UsageReading& r) {
        limitReading = r;
        askAgainAt = 0;
        halt = "paused"; haltCode = waitCause = reachedLimit(r, arm);
        haltMessage = haltCode == "cli.usage.weekly_full" ? "weekly usage is at 100%" : "five-hour usage is at or above the pause limit";
    };
    // MG-4858: the same for a refused limit in the login's record; the figures may be missing or below the limits.
    auto reachRefusedLimit = [&](const Error& h, const std::optional<UsageReading>& r) {
        limitReading = r && validateUsageReading(*r).ok() ? r : std::nullopt;
        askAgainAt = r ? r->askAgainAt : 0;
        halt = "paused"; haltCode = waitCause = h.code; haltMessage = h.message;
    };
    // MG-4573: a headroom refusal waits like a limit (with --wait-for-reset); its code stays the headroom code.
    auto reachHeadroom = [&](const UsageReading& r, const HeadroomRefusal& h) {
        limitReading = r;
        askAgainAt = 0;
        halt = "paused"; haltCode = waitCause = h.code; haltMessage = h.message;
    };
    std::optional<std::int64_t> lastSend = lastSendStart(run);
    const std::int64_t sentBefore = lastSend.value_or(-1);  // MG-5323: the last start of a runner before this one
    const std::int64_t sendsBefore = startedSends(run);  // FR-010: the per-send sequence starts from the folder's attempts
    bool quietWaiting = false;
    std::atomic<int> recordWrites{0};
    auto writeRecord = [&](const fs::path& p, const Json& j) -> Status {  // FR-008: the test-only write seam
        if (opt.failWriteAt > 0 && ++recordWrites == opt.failWriteAt)
            return Status::fail("factory.io", "the record could not be written (planted write failure)");
        return saveJson(p, j);
    };
    const Json routeIdentity = rt.identity();
    const bool canWait = opt.waitForReset && rt.usesSubscriptionGuard() && static_cast<bool>(opt.usage);  // MG-3910
    const std::string purpose = pin.value()["purpose"].asString("dev");
    std::string version = thisBuild().engineVersion;  // "midigenesis <version>"
    if (const auto sp = version.rfind(' '); sp != std::string::npos) version = version.substr(sp + 1);
    const std::string actor = "tool:midigenesis-factory@" + version;  // §3: an actor on every record and transformation
    // MG-3771: the run id (when the folder was planned with one) and the build that sends, for the song record header.
    std::string runId;
    if (auto id = loadJson(run / kRunIdFile)) runId = (*id)["run_id"].asString();
    Json buildBlock(JsonObject{{"version", Json(version)}, {"commit", Json(thisBuild().sourceCommit)},
                               {"binary_sha256", Json(opt.programSha256)}, {"gated", Json(!opt.gateRef.empty())}});
    if (!opt.gateRef.empty()) buildBlock["gate_ref"] = Json(opt.gateRef);
    std::string consentReceipt = "none";  // §3: consent.receipt_id = sha256 of the consent.json bytes the run checked
    if (auto c = platform::readLimited(approvalFile(run), std::size_t{1} << 20); c.ok()) consentReceipt = "consent:" + sha256Hex(c.value());
    Json budget(JsonObject{{"receipt_id", Json("none")}, {"usage_source", Json("none")}});
    std::optional<Error> gateHold;  // MG-4462: the stored hold the gate found for the song it lets through (under m); refused unsent
    const std::int64_t limitHold = std::max(opt.holdUntil, sessionLimitUntil(run, now()));  // MG-4047

    // MG-4227: the route may send nothing now (Offline or "Local only" in the studio): the batch pauses by that name, never by a missing
    // usage reading, and goes on only when a person starts it again.
    auto routeHolds = [&]() -> bool {
        const auto hold = rt.sendHold();
        if (!hold) return false;
        halt = "paused"; haltCode = hold->code;
        haltMessage = hold->message + "; the batch is paused and no further song was touched; start it again to go on";
        return true;
    };
    // MG-3909: an alias arm keeps the folder's resolved model and its boundaries (model-resolved.json, under m).
    const bool aliasArm = !arm.modelAlias.empty();
    const ModelRecord modelRecord = aliasArm ? readModelRecord(run, arm.modelAlias) : ModelRecord{};
    Json modelState = aliasArm ? settledByConsent(modelRecord.state, loadJson(approvalFile(run))) : Json();
    const auto saveModelState = [&] {  // under m; without this record a later change could go unseen, so no further song starts
        if (saveJson(run / kModelResolvedFile, modelState).ok()) return;
        tellStop(kModelResolvedFile);
        if (!halt.empty() && halt != "paused") return;
        fs::path file = run / kModelResolvedFile;
        halt = "stopped"; haltCode = kModelRecordUnsavedCode;
        haltMessage = "the record of the model that answered could not be written (" + pathToUtf8(file.make_preferred()) + "); no further song is sent";
    };
    // A mark that an earlier consent could not write is written now; the end check reads the accepted models from this file.
    if (aliasArm && modelRecord.problem.empty() && !work.empty() && modelState.dump() != modelRecord.state.dump()) saveModelState();
    std::mutex seenMutex;  // MG-4562: guards modelSeen only and is never held for long, so a changed model is known before m is free
    std::string modelSeen = aliasArm ? modelState["model"].asString() : std::string();

    auto fileSet = [](const fs::path& p) {  // a file being created or deleted cannot be read: treated as present (hold)
        std::error_code ec;
        return fs::exists(p, ec) || static_cast<bool>(ec);
    };
    const RunControl* asked = opt.control.get();
    const auto personHolds = [&] {  // the short look of the waits; the gate then says which it was
        return (asked && (asked->stop || asked->pause)) || fileSet(run / "STOP") || fileSet(run / "PAUSE");
    };
    // The stops that come from outside the run. They need no lock, so look() and lastLook() ask the same two functions.
    struct Stop { std::string state, code, message, event, detail; };  // event "": none is written
    const std::string lockName = pathToUtf8((run / "runner.lock").make_preferred()), logName = pathToUtf8((run / "events.log").make_preferred());
    const std::string kSaved = " No further song was started; the songs so far are saved.", kWhenFree = " Start the run again when the file is free.";
    const auto lockAnswer = [&]() -> Status {  // MG-5245: short, because it is asked under m
        const platform::HeldFileWait brief(std::chrono::milliseconds(100));
        Status s = checkRunnerLock(run, owner);
        if (!s.ok() && s.error().code == "factory.runner_lost") {  // missing for a moment while it is replaced: two looks in a row
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            s = checkRunnerLock(run, owner);
        }
        return s;
    };
    // MG-5245 FR-006 to FR-008: may a song start by the lock? A reason to end the run, or `wait`, or neither: just read with this runner's
    // name, and renewed less than kLockStartSeconds ago. `waited`: the seconds that the song has waited.
    auto lockLook = [&](bool& wait, double waited) -> std::optional<Stop> {
        const Status s = superseded ? Status::fail("factory.runner_superseded", "") : lockAnswer();
        if (!s.ok() && s.error().code == "factory.runner_superseded") {  // MG-3675 FR-002
            superseded = true;
            return Stop{"stopped", s.error().code, "another runner took this run folder over; this runner sends nothing more", "superseded", s.error().code};
        }
        if (!s.ok() && s.error().code == "factory.runner_lost")
            return Stop{"stopped", s.error().code, lockName + " is gone; no further song was started. Start the run again.", "", ""};
        std::lock_guard<std::mutex> g(lockMutex);
        const std::int64_t age = ageOf(renewed);
        if (s.ok() && age < kLockStartSeconds) return std::nullopt;
        if (!lockGivenUp && waited <= kTakeoverSeconds) {
            wait = true;
            return std::nullopt;
        }
        const Error why = lockFailure ? *lockFailure : s.ok() ? Error{"factory.lock_held", ""} : s.error();
        const std::string seconds = std::to_string(std::max(age, static_cast<std::int64_t>(waited))) + " seconds";
        std::string text = "The batch stopped: ";
        if (why.code == "factory.lock_held")
            text += lockName + " could not be renewed for " + seconds + (lockFailure || !s.ok() ? ", because another program has it open." : ".") + kSaved + kWhenFree;
        else if (why.code == "factory.lock_unreadable")
            text += lockName + " is damaged and could not be read for " + seconds + "." + kSaved + " Check that no other batch runs in this folder, delete the file, then start the run again.";
        else if (why.code == "factory.lock_claimed")
            text += "for " + seconds + " another runner seemed to be taking this folder (" + lockName + ".claim)." + kSaved + " Start the run again in two minutes.";
        else
            text += lockName + " could not be written for " + seconds + " (" + why.message + ")." + kSaved + " Start the run again when that is solved.";
        return Stop{"stopped", "factory.lock_held", text, "", ""};
    };
    // Without `lockWaits` a lock that isn't ready is no reason: the gate or the last look asks again before a song starts.
    auto toldToStop = [&](bool* lockWaits = nullptr, double waited = 0) -> std::optional<Stop> {  // another runner, the lock, STOP or PAUSE
        bool wait = false;
        if (auto stop = lockLook(wait, waited)) return stop;
        if (lockWaits) *lockWaits = wait;
        if (fileSet(run / "STOP")) return Stop{"stopped", "factory.stop_file", "the STOP file is set", "", ""};
        if (asked && asked->stop) return Stop{"stopped", "factory.stop_asked", "Stop was asked", "", ""};  // MG-4852: the window; MG-4848: Ctrl+C
        if (fileSet(run / "PAUSE")) return Stop{"paused", "factory.pause_file", "the PAUSE file is set", "", ""};
        if (asked && asked->pause) return Stop{"paused", "factory.pause_asked", "Pause was asked", "", ""};
        return std::nullopt;
    };
    auto consentGone = [&]() -> std::optional<Stop> {  // MG-3675 FR-003: on a subscription route the consent must still cover a send now
        if (!rt.usesSubscriptionGuard()) return std::nullopt;
        std::optional<Error> inUse;
        const auto c = readApproval(run, inUse);
        if (inUse) return Stop{"paused", inUse->code, inUse->message, "", ""};
        std::string why = c ? consentStale(*c, res.planSha256, routeIdentity["cli_version"].asString(), opt.programSha256, now(),
                                           opt.consentMaxAgeSeconds)
                            : std::string("plan");
        if (why.empty()) why = consentTakenBack(*c, run, opt.consentStore);  // MG-4365
        if (!why.empty())
            return Stop{"paused", "consent.stale",
                        consentStaleMessage(why, "this send", ""), "consent_stale", why};
        if (const std::string other = arm.route == "cli" ? configDirDiffers(*c, configDir) : std::string(); !other.empty())
            return Stop{"paused", "factory.config_dir_changed", other, "config_dir_changed", ""};  // MG-3911: approved anew for another login
        return std::nullopt;
    };
    auto takenAway = [&]() -> std::optional<Stop> {  // MG-5386: another plan took this run's songs over since it started, or the old folder doesn't name this one any more
        const std::string ending = "; no further song was started, and the songs so far are saved";
        Status s = checkTakenOver(run, workSongs, ending);
        if (s.ok()) s = checkTakeOverStands(run, workSongs, ending);
        return s.ok() ? std::nullopt : std::optional<Stop>(Stop{"paused", s.error().code, s.error().message, "", ""});
    };
    // MG-4672: the only place where this run asks for a usage reading. Reading the usage starts Claude Code, so the approval is asked for
    // right before it, and the reader asks the same question again before each start of its own (UsageConsent). `gone`: why there is no
    // reading; the caller ends the run for it.
    auto askUsage = [&](const std::function<std::optional<UsageReading>()>& read, std::optional<Stop>& gone) -> std::optional<UsageReading> {
        const UsageConsent consent([&]() -> std::optional<Error> {
            if (!gone && (gone = consentGone()))
                if (auto taken = takenAway()) gone = std::move(taken);  // MG-5386: a take-over ends the approval too, and it is the true reason
            return gone ? std::optional<Error>(Error{gone->code, gone->message}) : std::nullopt;
        });
        if (UsageConsent::refusal()) return std::nullopt;
        std::optional<UsageReading> r;
        try { r = read(); } catch (...) { r.reset(); }
        if (gone) r.reset();
        return r;
    };
    // MG-4562: a song is booked, but the way to the program's start (a new sender, the check of the program) can take seconds: the last
    // look. Without m, which another job may hold through a usage reading; stopComing says what an ended song has found meanwhile, and
    // the route looks at Offline itself. A song that is only being closed is no reason here: a good reply must not refuse a booked song.
    // MG-5245 FR-017: it never waits itself; when only the lock isn't ready it says so, and the worker waits with the booked song.
    struct Booked {
        double waited = 0;        // seconds, for the lock
        bool lockWaits = false;   // nothing was started, and only because of the lock (or of a quiet time that began during a wait)
        bool quiet = false;
        bool tooLate = false;     // after the wait the run had ended already
        std::optional<Stop> end;  // the wait was too long, the lock is lost, or another program holds the approval
        std::string back;         // MG-5323: the refusal's code; the booking is taken back and the song stays to be sent
    };
    auto quietNow = [&] { return !opt.quietDir.empty() && (fileSet(opt.quietDir / "QUIET") || fileSet(opt.quietDir / "gate.lock")); };  // FR-007
    const Error toldBefore{kRunStoppingCode, "the run was told to stop before this song started; nothing was sent"};
    auto lastLook = [&](Booked& b) -> std::optional<Error> {
        b.lockWaits = b.quiet = false;
        if (stopComing) return toldBefore;
        bool wait = false;
        if (auto stop = toldToStop(&wait, b.waited)) {
            if (stop->code == "factory.lock_held" || stop->code == "factory.runner_lost") b.end = std::move(stop);
            return toldBefore;
        }
        if (auto taken = takenAway()) {
            b.end = std::move(taken);
            return toldBefore;
        }
        if (auto gone = consentGone()) {
            if (gone->code == "consent.unreadable") b.end = std::move(gone);  // FR-020: held, not withdrawn
            return toldBefore;
        }
        b.quiet = !wait && b.waited > 0 && quietNow();
        b.lockWaits = wait || b.quiet;
        if (!b.lockWaits) return std::nullopt;
        return Error{kRunStoppingCode, "the runner's lock could not be checked before this song started; nothing was sent"};
    };
    // MG-5245: one round of a wait, without m: try to renew the lock, else tell the wait (at 5 s, once) and rest for a second.
    std::optional<std::chrono::steady_clock::time_point> waitTold;  // under m, as the next one
    bool waitLineSaid = false;
    auto restFor = [&](int ms) {
        for (int left = ms; left > 0 && !(asked && (asked->stop || asked->pause)); left -= 200)
            std::this_thread::sleep_for(std::chrono::milliseconds(std::min(left, 200)));
    };
    auto waitRound = [&](double& waited, bool forLog, int cell = 0, int attempt = 0) {
        const Moment from = moment();
        const auto began = std::chrono::steady_clock::now();
        const bool renewedNow = !forLog && [&] {
            const platform::HeldFileWait brief(std::chrono::milliseconds(1000));
            return renew(false);
        }();
        std::string code = "factory.log_unreadable";
        if (!forLog) {
            std::lock_guard<std::mutex> g(lockMutex);
            code = lockFailure ? lockFailure->code : std::string("factory.lock_unsure");  // no hold was seen, for example after standby
        }
        if (!renewedNow || waited > 1) {
            std::lock_guard<std::mutex> lock(m);
            if (!waitTold) {
                waitTold = began;
                appendEvent(run, now(), "lock_wait", cell, attempt, "waiting", code);
            }
            if (!waitLineSaid && std::chrono::steady_clock::now() - *waitTold >= std::chrono::seconds(5)) {
                waitLineSaid = true;
                const std::string line =
                    forLog ? "It can't be told whether the next song was started before: " + logName + " can't be read. No song starts until it can."
                    : code == "factory.lock_unreadable" ? lockName + " is damaged and can't be read. No song starts until it can."
                    : code == "factory.lock_claimed"    ? "Another runner may be taking this folder. No song starts until that is clear."
                    : code == "factory.lock_unsure"     ? lockName + " can't be used at the moment. No song starts until it is free."
                    : code == "factory.lock_held"       ? "Another program has " + lockName + " open. No song starts until it is free."
                                                        : lockName + " can't be written. No song starts until it can.";
                if (opt.print) opt.print(line);
                if (opt.onWaiting) opt.onWaiting(line);
            }
        }
        if (!renewedNow) restFor(1000);
        else if (waited > 0) restFor(200);  // renewed, and yet not readable at the look before
        // 0.1: the look before this round
        waited += 0.1 + std::max(static_cast<double>(ageOf(from)), std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count());
    };
    const auto waitIsOver = [&] {  // under m
        if (std::exchange(waitTold, std::nullopt)) appendEvent(run, now(), "lock_free", 0, 0, "running");
        if (std::exchange(waitLineSaid, false) && opt.onWaiting) opt.onWaiting("");
    };

    enum Gate { kStop = 0, kGo = 1, kWait = 2, kClosing = 3, kLock = 4, kLog = 5, kWaitOwn = 6 };  // kWaitOwn: MG-4573, until one of this run's songs has ended
    const auto stops = [&](const std::optional<Stop>& found) {  // under m: the run ends for this reason
        if (!found) return false;
        halt = found->state; haltCode = found->code; haltMessage = found->message;
        if (!found->event.empty()) appendEvent(run, now(), found->event, 0, 0, found->state, found->detail);
        return true;
    };
    // MG-3656 amendment 002: the planned USD-eq cap, from the records (in-flight sends at the worst case). `more`: what is to be added.
    auto capReached = [&](double more) {
        if (usdCap <= 0) return false;
        const Spend sp = spendSoFar(run, usdWorst);
        if (sp.usdEq + more <= usdCap + 1e-9) return false;
        halt = "paused"; haltCode = "factory.cap_usd";
        haltMessage = "spend so far " + Json(sp.usdEq).dump() + " USD-eq (" + std::to_string(sp.atReported) + " at reported cost, " +
                      std::to_string(sp.atWorst) + " at the worst case) plus one cell's worst case " + Json(usdWorst).dump() +
                      " would pass the planned cap " + Json(usdCap).dump() + "; nothing more was sent";
        appendEvent(run, now(), "cap_usd", 0, 0, "paused", Json(sp.usdEq).dump());
        return true;
    };
    auto look = [&](double waited, double waitedLog) -> int {  // under m: every stop that needs no usage reading; kClosing: another job's song is being closed
        if (!halt.empty() || next >= work.size()) return kStop;
        bool lockWaits = false;
        if (stops(toldToStop(&lockWaits, waited))) return kStop;
        if (lockWaits) return kLock;  // MG-5245
        if (attemptsTold) {  // MG-5245 FR-015: "can't tell" is no answer; before the cost cap, which reads the same files
            const platform::HeldFileWait brief(std::chrono::milliseconds(100));
            if (!attemptsSeen(run, work[next]->number).sure) {
                if (waitedLog <= kTakeoverSeconds) return kLog;
                halt = "stopped"; haltCode = "factory.log_unreadable";
                haltMessage = "The batch stopped: for " + std::to_string(static_cast<std::int64_t>(waitedLog)) +
                              " seconds it could not be told whether the next song was started before, because " + logName + " can't be read." + kSaved + kWhenFree;
                return kStop;
            }
        }
        waitIsOver();
        if (!modelRecord.problem.empty()) {  // MG-3909 FR-016
            halt = "paused"; haltCode = kModelRecordUnreadableCode;
            haltMessage = modelRecord.problem + ", so nobody can tell whether the model changed; nothing was sent. Read the cells and approve "
                          "again with `factory consent --run DIR --plan-sha256 SHA`: the record is then made again from the cells, and a damaged "
                          "file is kept under another name. If a folder has this name, move it away first";
            return kStop;
        }
        if (aliasArm && pendingOf(modelState).size() > 0) {  // MG-3909 FR-007: never mix models silently
            const Json last = pendingOf(modelState).asArray().back();
            halt = "paused"; haltCode = kModelChangedCode;
            haltMessage = "the CLI now answers the alias " + arm.modelAlias + " with " + last["to"].asString() + ", not " +
                          last["from"].asString() + " (from cell " + std::to_string(last["cell"].asInt()) +
                          "); read the cells and approve again with `factory consent --run DIR --plan-sha256 SHA`; nothing was sent";
            return kStop;
        }
        if (routeHolds()) return kStop;  // MG-4227: before the usage reading, which starts Claude Code
        if (now() < limitHold) {  // MG-4047: the session limit that a reply named has not reset yet
            halt = "paused"; haltCode = "factory.session_limit";
            haltMessage = "a reply named the session limit; it resets " + estTime(limitHold);
            if (canWait) waitCause = haltCode;  // MG-3910
            else haltMessage += "; nothing was sent, run again after that";
            return kStop;
        }
        if (opt.capCells && res.sends >= *opt.capCells) { halt = "paused"; haltCode = "factory.cap"; haltMessage = "the cell cap is reached"; return kStop; }
        if (capReached(usdWorst)) return kStop;
        if (quietNow()) {  // FR-007
            if (!quietWaiting) appendEvent(run, now(), "quiet_wait", 0, 0, "waiting", estTime(now()));
            quietWaiting = true;
            return kWait;
        }
        if (quietWaiting) {
            quietWaiting = false;
            appendEvent(run, now(), "quiet_end", 0, 0, "running", estTime(now()));
        }
        if (stops(takenAway()) || stops(consentGone())) return kStop;
        return firstClosing() ? kClosing : kGo;  // MG-5223, last: the cost cap above reads every record
    };
    // under m, on a subscription route: FR-009: re-read before every send. `others`: songs under way beside this one; `before`, `seq`:
    // the latest start and the number of starts without this song.
    auto readUsage = [&](int cell, int others, std::optional<std::int64_t> before, std::int64_t seq, Booked* booked = nullptr) -> int {
        std::optional<UsageReading> reading;
        std::optional<Stop> gone;  // MG-4672
        if (opt.usage) {
            reading = askUsage(opt.usage, gone);
            if (reading) reading->sendsSeen = seq;  // taken now, under the start lock: after every started send
        } else {
            reading = typedInReading(run);
        }
        if (!reading && routeHolds()) return kStop;  // MG-4227: Offline came while the usage was read
        if (asked && asked->stop && stops(toldToStop())) return kStop;  // MG-4848: it may have cut the reading short
        if (stops(gone)) return kStop;
        auto u = checkUsage(reading, arm, now(), before, seq);
        // MG-3929 amendment 001, MG-4462 FR-003, FR-007: typed figures and the usage report alike never get past the stored
        // hold. A hold refuses this song before the program check: it gets an attempt with state refused and the hold's code,
        // and the run stops (extra usage) or pauses (every other hold code) as at the route's last look.
        {
            std::optional<Error> hold;
            try { hold = opt.usageHold ? opt.usageHold() : rt.usageHold(); } catch (...) {
                halt = "paused"; haltCode = "factory.usage_unknown"; haltMessage = "the usage hold could not be checked; nothing was sent";
                return kStop;
            }
            // MG-4858: a refused limit marks no song, as a reached one. With --wait-for-reset it is waited for, and so is the
            // reading that a lost record needs.
            const bool asks = canWait && !(reading && reading->neverAskAgain);
            if (hold && refusedLimitCode(hold->code)) {
                const bool byFigures = u.code == "cli.usage.weekly_stop" || u.code == "cli.usage.five_hour_pause";
                if (!byFigures) {
                    if (asks) {
                        reachRefusedLimit(*hold, reading);
                    } else {
                        halt = usageHoldStops(hold->code) ? "stopped" : "paused"; haltCode = hold->code; haltMessage = hold->message;
                    }
                    return kStop;
                }
                hold.reset();  // the figures say it too: below, as before
            }
            if (hold && asks && hold->code == kUsageStateMissingCode && u.code == "factory.usage_unknown") {
                figuresMissing(reading);
                return kStop;
            }
            if (hold) {
                gateHold = std::move(hold);
                budget = Json(JsonObject{{"receipt_id", Json("none")}, {"usage_source", Json("none")}});
                return kGo;
            }
        }
        // MG-4573 (ruling 356): a reading without a five-hour figure (a reply's weekly event) or read before this run's last song ended never
        // answers the five-hour check: one full reading first; without one, pause, also with no estimate (MG-5323 FR-004: the unknown
        // figure can be 99%). A full report with only the weekly figure is an answer (MG-3770 FR-003): with a known use one song at a time goes (ruling 533, below).
        const UsageEstimate est = usageEstimate(run, arm);
        // MG-5323: a shared figure of the second in which the runner before started its last song, or older, doesn't hold that song's use.
        const auto tooOld = [&](const UsageReading& r) { return r.readAt < lastEnded || (r.shared && r.readAt <= sentBefore); };
        const auto noAnswer = [&] { return u.halt.empty() && (!u.reading.fiveHourReported || tooOld(u.reading)); };
        if (noAnswer()) {
            // A source with no full report of its own (typed-in figures, tests): its own reading is one, a shared one or a reply's isn't.
            bool fullHad = !opt.usageFull && !u.reading.shared && u.reading.source != kUsageStreamSource;
            std::optional<UsageReading> full;
            if (opt.usageFull) {
                full = askUsage([&] { return opt.usageFull(std::max(lastEnded, sentBefore + 1)); }, gone);
                if (full) full->sendsSeen = seq;
            }
            if (!full && routeHolds()) return kStop;
            if (asked && asked->stop && stops(toldToStop())) return kStop;  // MG-4848
            if (stops(gone)) return kStop;  // MG-4672
            if (full) {
                reading = full;
                u = checkUsage(reading, arm, now(), before, seq);
                fullHad = !tooOld(*full);
            }
            if (noAnswer() && (!fullHad || (est.fiveHour && tooOld(u.reading)))) {
                u.halt = "paused"; u.code = "factory.usage_unknown";
                u.message = "no five-hour usage figure could be read before cell " + std::to_string(cell) + "; this song was not sent";
            }
        }
        const std::string note = figures(u.reading) + " estimate_five_hour=" + (est.fiveHour ? Json(*est.fiveHour).dump() : std::string("none")) + " from=" + est.from;
        // MG-4573: an estimate that alone reaches the pause limit pauses at once, before the figure check's wait (no reset helps)
        if (u.reading.fiveHourReported && est.fiveHour && *est.fiveHour >= arm.pauseLimit) {
            const HeadroomRefusal whole = usageHeadroom(u.reading, est, arm, others, cell);
            appendEvent(run, now(), "usage_headroom", cell, 0, whole.state, note + " whole_limit");
            halt = whole.state; haltCode = whole.code; haltMessage = whole.message;
            return kStop;
        }
        // MG-4573 (spec US2 scenario 2): a figure at the limit before any estimate exists says so.
        const bool figureLimit = u.code == "cli.usage.weekly_stop" || u.code == "cli.usage.five_hour_pause";
        const std::string noEstimate = figureLimit && est.from == "none" ? "; no estimate yet" : "";
        if (canWait && figureLimit) {
            reachLimit(*reading);  // MG-3910: waited for once every going send has ended
            haltMessage += noEstimate;
            return kStop;
        }
        if (canWait && u.code == "factory.usage_unknown" && !(reading && reading->neverAskAgain)) {
            figuresMissing(reading);
            return kStop;
        }
        if (!u.halt.empty()) { halt = u.halt; haltCode = u.code; haltMessage = u.message + noEstimate; return kStop; }
        // MG-4573: start no song that the usage left cannot finish (this song and every song still going at one estimate each)
        const HeadroomRefusal h = usageHeadroom(u.reading, est, arm, others, cell, booked == nullptr);
        if (h.waitOwn) {  // ruling 327: it fits alone; one of this run's own songs ends first, then the usage is read again
            aloneWaitIsOver();
            appendEvent(run, now(), "usage_wait_own", cell, 0, "waiting", note + " going=" + std::to_string(others));
            if (std::exchange(ownWaitSaid, cell) != cell && opt.print) opt.print(h.message);  // once for each waiting song, not by every job
            return kWaitOwn;
        }
        if (!h.code.empty()) {
            appendEvent(run, now(), "usage_headroom", cell, 0, canWait ? "paused" : h.state, note + " going=" + std::to_string(others));
            if (canWait) reachHeadroom(u.reading, h);  // MG-3910: waited for once every going send has ended
            else { halt = h.state; haltCode = h.code; haltMessage = h.message; }
            return kStop;
        }
        // MG-5323: nobody can tell yet what one song uses, so no song starts beside another one. A song that ends without a figure of a
        // whole song changes nothing here: one waiting song starts alone, the others wait again. Ruling 531: also when the login shows no
        // five-hour figure, which may come only with the first message. A whole song after which there still was none: the login has none.
        // Ruling 533: with a known use and no figure to compare it with, one song at a time until a figure appears.
        const bool noFigure = !u.reading.fiveHourReported && est.fiveHour.has_value();
        const bool alone = noFigure || (!usageKnown(est, arm) && (u.reading.fiveHourReported || est.fullNoFigure == 0));
        if (alone && others > 0) {
            const std::string unknown = noFigure ? "your usage report shows no five-hour figure, so this run can't tell whether another song still fits"
                                                 : "this run can't tell yet how much of your five-hour usage one song takes";
            const std::string number = std::to_string(cell);
            if (booked) {  // it never waits for another song (MG-5245)
                const HeadroomRefusal beside{"paused", "factory.usage_headroom_five_hour",
                                             unknown + ", and other songs are still being made; cell " + number + " was not started; this song was not sent"};
                booked->back = beside.code;
                appendEvent(run, now(), "usage_headroom", cell, 0, "paused", note + " going=" + std::to_string(others));
                if (canWait) reachHeadroom(u.reading, beside);
                else { halt = beside.state; haltCode = beside.code; haltMessage = beside.message; }
                return kStop;
            }
            if (aloneWaitSaid != cell) {  // once for each waiting song, not by every job
                aloneWaitSaid = cell;
                appendEvent(run, now(), "usage_wait_own", cell, 0, "waiting", note + " going=" + std::to_string(others));
                const std::string line = others == 1 ? "Only one song is being made for now: " + unknown + ". Cell " + number + " waits until that song has ended."
                                                     : "No further song starts for now: " + unknown + ". Cell " + number + " waits until the " + std::to_string(others) +
                                                           " songs that are being made have ended.";
                if (opt.print) opt.print(line);
                if (opt.onWaiting) opt.onWaiting(line);
            }
            return kWaitOwn;
        }
        Json figuresBefore = readingJson(u.reading);
        budget = Json(JsonObject{{"receipt_id", Json("usage:" + sha256Hex(figuresBefore.dump()))}, {"usage_before", figuresBefore},
                                 {"usage_source", Json(opt.usage ? (u.reading.source.empty() ? std::string("reader") : u.reading.source)
                                                                 : std::string("entered"))}});
        // owner decision 218: the /usage text is the audit source, undocumented (MG-3769: the CLI runner's reader too)
        if (u.reading.source == "cli-usage-text" || u.reading.source == "reader" || u.reading.source.rfind("shared-", 0) == 0 ||
            u.reading.source == kUsageStreamSource)
            budget["source_documented"] = Json(false);
        if (u.reading.shared) budget["usage_shared"] = Json(true);  // MG-3929
        return kGo;
    };
    // MG-5223: under m: may the next send start? The usage reading can take minutes, and a stop can come meanwhile (another job's
    // reply, a STOP file, Offline, ...), so every stop is looked at again after it, right before the song is booked.
    auto gate = [&](double waited, double waitedLog) -> int {
        int g = look(waited, waitedLog);
        if (g == kGo && rt.usesSubscriptionGuard()) {
            if (g = readUsage(work[next]->number, going, lastSend, sendsBefore + res.sends); g == kGo) g = look(waited, waitedLog);
            if (g != kGo) gateHold.reset();  // a hold found by this reading counts for this look only
        }
        if (g == kGo || g == kStop || g == kWait) aloneWaitIsOver();  // MG-5323: it starts, nothing more starts, or a quiet time holds it
        return g;
    };

    // MG-5245 FR-017: a booked song has waited for the lock: the cost cap (which counts it already) and the usage once more. The route asks
    // Offline, the usage hold and the program again itself. An error: the song isn't started.
    // A run that has ended itself meanwhile starts no further song, a booked one neither.
    auto askAgain = [&](int cell, std::int64_t started, std::optional<std::int64_t> sendBefore, Json& rec, std::optional<Error>& hold, Booked& b) -> std::optional<Error> {
        std::lock_guard<std::mutex> lock(m);
        waitIsOver();
        if (!halt.empty()) {
            b.tooLate = true;
            return toldBefore;
        }
        const bool stop = capReached(0) || (rt.usesSubscriptionGuard() && readUsage(cell, going - 1, lastSend == started ? sendBefore : lastSend,
                                                                                    sendsBefore + res.sends - 1, &b) != kGo);
        hold = std::exchange(gateHold, std::nullopt);
        if (!stop && rt.usesSubscriptionGuard()) rec["budget"] = budget;
        return stop ? std::optional<Error>(toldBefore) : std::nullopt;
    };

    auto worker = [&]() {
        std::unique_ptr<RouteSender> sender;
        double waited = 0, waitedLog = 0;  // MG-5245: seconds that this job has waited at the gate since its last song, for the lock and for the log
        while (true) {
            const Cell* cell = nullptr;
            int attempt = 0;
            std::int64_t started = 0;
            std::optional<Error> heldBefore;  // MG-4462: refused by the stored hold at the gate; nothing is started
            Json rec;
            fs::path dir;
            bool waitQuiet = false, waitFile = false, waitLog = false, waitOwn = false;
            int ownSeen = 0;
            std::optional<std::int64_t> sendBefore;
            {
                std::unique_lock<std::mutex> lock(m);
                // MG-5223: this job's own song is closed here, so it waits only for other jobs; the wait lets go of m.
                const auto noneClosing = [&] { return !firstClosing() || !halt.empty() || next >= work.size(); };
                if (!noneClosing()) {
                    if (opt.onStep) opt.onStep("waits", 0);
                    if (!closed.wait_for(lock, std::chrono::milliseconds(opt.closingLineMs), noneClosing)) {
                        if (opt.print)
                            opt.print("cell " + std::to_string(firstClosing()) +
                                      (rt.usesSubscriptionGuard() ? ": the reply has come; the next song waits until the usage after it has been read."
                                                                  : ": the reply has come; the next song waits until its record is finished."));
                        closed.wait(lock, noneClosing);
                    }
                }
                const bool halted = !halt.empty();  // after the wait: another song may have set it meanwhile
                int g = gate(waited, waitedLog);
                if (!halted) gateMessage = haltMessage;  // MG-4810
                if (g == kStop) return;
                if (g == kClosing) continue;  // a reply came during the reading: wait above, then look and read again
                if (g == kGo) {  // MG-4852: asked while the checks ran (the usage reading takes seconds)
                    // Counted first, looked at second: a window that asks now either holds this song or sees it in the count.
                    if (opt.control) ++opt.control->going;
                    bool lockWaits = false;
                    const bool stop = stops(toldToStop(&lockWaits, waited));
                    if (stop || lockWaits) {
                        if (opt.control) --opt.control->going;
                        gateHold.reset();
                        if (stop) return;
                        g = kLock;
                    }
                }
                waitQuiet = g == kWait;
                waitFile = g == kLock || g == kLog;
                waitLog = g == kLog;
                waitOwn = g == kWaitOwn;
                ownSeen = endings;
                if (g == kGo) {
                cell = work[next++];
                heldBefore = std::exchange(gateHold, std::nullopt);
                attempt = knownAttempt[cell->number] + 1;
                dir = attemptDir(run, cell->number, attempt);
                // MG-5245 FR-015: one step makes the folder or finds it there, so of two runners only one can start this attempt.
                std::error_code none;
                fs::create_directories(dir.parent_path(), none);
                if (attemptsSeen(run, cell->number).last >= attempt || (!fs::create_directory(dir, none) && fs::exists(dir, none))) {
                    appendEvent(run, now(), "song_taken", cell->number, attempt, "skipped", "another runner");
                    if (opt.print)
                        opt.print("cell " + std::to_string(cell->number) + ": this song has already been started, by another runner or by an earlier run; it isn't sent "
                                  "a second time. Don't rerun it until that run has ended.");
                    if (opt.control) --opt.control->going;
                    continue;
                }
                started = now();
                rec = Json(JsonObject{{"schema", Json(kAttemptSchema)}, {"song_id", Json(arm.label + ":" + std::to_string(cell->number))},
                                      {"label", Json(arm.label)}, {"purpose", Json(purpose)},
                                      {"route_assigned", Json(arm.route)}, {"route_actual", Json(rt.name())},
                                      {"route_match", Json(arm.route == rt.name())}, {"mock", Json(rt.isMock())},
                                      {"consent_receipt_id", Json(consentReceipt)}, {"budget", budget}, {"actor", Json(actor)},
                                      {"cell", Json(cell->number)}, {"title", Json(cell->title)},
                                      {"seed", Json(cell->seed)}, {"attempt", Json(attempt)}, {"state", Json("sending")},
                                      {"request_sha256", Json(sha256Hex(texts[cell->number]))}, {"route_identity", routeIdentity},
                                      {"started_at", Json(started)}, {"started_at_utc", Json(iso(started))}});
                if (!configDir.empty()) rec["claude_config_dir"] = Json(configDir);  // MG-3911 (path only)
                if (!runId.empty()) rec["run_id"] = Json(runId);  // MG-3771
                rec["build"] = buildBlock;
                if (auto st = orderStamp.find(cell->number); st != orderStamp.end()) rec["order"] = st->second;  // MG-3690
                if (!cell->anchor.isNull()) rec["anchor"] = cell->anchor;  // MG-3686
                rec["bench"] = benchPart(arm, rt.name(), routeIdentity["cli_version"].asString(arm.cliVersion), opt.programSha256,
                                         "sending", "", std::nullopt, false);  // MG-3526: a dead runner leaves a stopped cell
                if (auto s = writeRecord(dir / "record.json", rec); !s.ok()) {  // FR-005: no record, no send
                    halt = "stopped"; haltCode = s.error().code; haltMessage = "the record could not be written: " + s.error().message;
                    if (opt.control) --opt.control->going;  // MG-4852: it never started
                    fs::remove(dir, none);  // MG-4833: only an empty folder; a folder without a record means that something was sent
                    return;
                }
                // MG-4707 FR-005: a send whose start event is not in the events log would be invisible to the watch and the
                // recovery, so the run stops before it. Owner wording (draft) for the message. The test seam makes the append
                // itself fail (a folder that does not exist), so its result is what is checked.
                if (!appendEvent(opt.failStartEvent ? run / "events-unwritable" / "missing" : run, started, "start", cell->number, attempt, "sending")) {
                    halt = "stopped"; haltCode = "factory.event_unsaved";
                    if (opt.control) --opt.control->going;  // MG-4852: it never started
                    haltMessage = "The start of cell " + std::to_string(cell->number) +
                                  " could not be written to the events log, so this cell was not sent. Free the disk or fix the folder, then "
                                  "run again.";  // owner wording (research second read, draft)
                    // Research second read: nothing was sent, so no attempt is recorded: the attempt folder written just now is
                    // taken away and the next `factory run` sends the cell. When it can't be taken away, its record is put right
                    // as not sent (refused, sent false) and the cell is left to `factory rerun` (the careful side).
                    std::error_code gone;
                    fs::remove_all(dir, gone);
                    if (gone || fs::exists(dir)) {
                        rec["state"] = Json("refused");
                        rec["code"] = Json("factory.event_unsaved");
                        rec["sent"] = Json(false);
                        rec["next_action"] = Json("nothing was sent; free the disk or fix the folder, then factory rerun --cell " +
                                                  std::to_string(cell->number));
                        (void)writeRecord(dir / "record.json", rec);
                    }
                    return;
                }
                if (second.attempt > 0)  // MG-4409, MG-5423: who asks later sees that this second send was accepted
                    appendEvent(run, started, second.event, cell->number, second.attempt, second.state, "attempt " + std::to_string(attempt));
                sendBefore = std::exchange(lastSend, started);
                ++res.sends;
                ++res.songsSent;  // MG-4810: taken back below when it did not leave
                ++going;  // MG-4573
                }
            }
            if (waitFile) {  // MG-5245
                waitRound(waitLog ? waitedLog : waited, waitLog);
                continue;
            }
            if (!waitQuiet) waited = waitedLog = 0;
            if (waitOwn) {  // MG-4573 (ruling 327): outside the start lock, until one of this run's songs has ended, the run halts or a person stops it
                while (!personHolds()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(std::clamp(opt.quietPollMs, 1, 200)));
                    std::lock_guard<std::mutex> lock(m);
                    if (endings != ownSeen || !halt.empty()) break;
                }
                continue;
            }
            if (waitQuiet) {  // FR-007: outside the start lock; STOP and PAUSE still end the wait at the next look
                // MG-4848: in short steps, so a Stop or a Pause is seen at once
                for (int left = std::max(1, opt.quietPollMs); left > 0; left -= 200) {
                    if (personHolds()) break;
                    std::this_thread::sleep_for(std::chrono::milliseconds(std::min(left, 200)));
                }
                continue;
            }
            if (!sender) sender = rt.makeSender();
            sender->onContinuation = [&, attempt, number = cell->number](int n) {  // MG-3930
                appendEvent(run, now(), "continuation", number, attempt, "sending", "continuation " + std::to_string(n));
            };
            sender->onNoOutput = [&, attempt, started, number = cell->number](bool outputCame) {  // MG-4200: it only tells
                const std::int64_t t = now(), seconds = std::max<std::int64_t>(0, t - started);
                const std::string minutes = std::to_string(seconds / 60), who = "cell " + std::to_string(number) + ": ";
                if (outputCame) {
                    const auto write = [&run, t, number, attempt, seconds] { return appendEvent(run, t, "first_output", number, attempt, "sending", std::to_string(seconds)); };
                    if (!write()) {
                        std::lock_guard<std::mutex> later(owedMutex);
                        owed.push_back(write);
                    }
                } else {
                    appendEvent(run, t, "no_output", number, attempt, "sending", "factory.no_output");
                }
                std::lock_guard<std::mutex> lock(m);
                if (opt.print)
                    opt.print(outputCame ? who + "output has come, " + minutes + " min after the start."
                                         : who + "Claude Code has written nothing for " + minutes +
                                               " min since its start. The request may have gone out; nothing is sent again by itself.");
            };
            sender->plannedArgvSha256.clear();  // MG-4574: the route compares it with the command line before the start
            for (const auto& row : pin.value()["cells"].asArray())
                if (row["number"].asInt() == cell->number && arm.route == "cli") sender->plannedArgvSha256 = row["argv_sha256"].asString();
            Booked booked;
            sender->lastLook = [&] { return lastLook(booked); };  // MG-4562
            SendOutcome out;
            for (bool again = false;; again = true) {  // MG-5245: only a wait for the lock comes back here; nothing was started then
                auto told = heldBefore ? std::nullopt : lastLook(booked);
                if (again && !told) told = askAgain(cell->number, started, sendBefore, rec, heldBefore, booked);
                if (told || heldBefore) {  // MG-4462: a stored hold is refused as the route does before the start, with the same code and text
                    const Error& why = told ? *told : *heldBefore;
                    out = SendOutcome();
                    out.response.failure = makeFailure(FailureKind::PolicyRefused, why.code, why.message);
                    out.reachedModel = false;
                } else {
                    out = sender->send(requestFor(arm, texts[cell->number], systems.count(cell->number) ? systems.at(cell->number) : std::string()), dir);
                }
                if (!booked.lockWaits) break;
                if (booked.quiet) restFor(1000);
                else waitRound(booked.waited, false, cell->number, attempt);
            }
            // MG-4858: a refused limit that another program stored since the gate: nothing was started, so the attempt is taken back and
            // the song stays to be sent. The log says so first (MG-4833: its start line counts as a start until then). When the log or the
            // folder can't be changed, the song keeps a refused attempt (below).
            // MG-5323: the same for a booked song that would go beside others while nobody can tell what a song uses; the halt is set already.
            if (!out.response.ok && !out.reachedModel.value_or(true) && (refusedLimitCode(out.response.failure.code) || !booked.back.empty())) {
                const Error limit{booked.back.empty() ? out.response.failure.code : booked.back, out.response.failure.message};
                std::lock_guard<std::mutex> lock(m);
                std::error_code ec;
                if (appendEvent(run, now(), "end", cell->number, attempt, "pending", limit.code) && (fs::remove_all(dir, ec), !ec) && !fs::exists(dir, ec) && !ec) {
                    --going;
                    ++endings;
                    if (opt.control) --opt.control->going;
                    --res.sends;
                    --res.songsSent;
                    if (lastSend == started) lastSend = sendBefore;
                    if (!canWait && !booked.back.empty() && haltCode == booked.back) haltMessage += "; the next start of the run sends it";
                    work.insert(work.begin() + static_cast<std::ptrdiff_t>(next), cell);
                    (void)writeStatusTsv(run, true);
                    if (halt.empty()) {
                        if (canWait) {
                            reachRefusedLimit(limit, std::nullopt);
                        } else {
                            halt = usageHoldStops(limit.code) ? "stopped" : "paused"; haltCode = limit.code; haltMessage = limit.message;
                        }
                    }
                    continue;
                }
            }
            // It waited, or a held file ends the run, and it is known that it didn't start: it counts as no send.
            const bool heldBack = (booked.waited > 0 || booked.end) && !out.response.ok && !out.reachedModel.value_or(true);
            {   // MG-5223: from here to the end of the loop body the song is being closed. No return, continue or break may come between:
                // the number is taken out as the last step, and other jobs wait for that.
                std::lock_guard<std::mutex> lock(closingMutex);
                closing.insert(cell->number);
            }
            if (opt.onStep) opt.onStep("reply", cell->number);
            const StreamFacts facts = out.facts ? *out.facts : streamFacts(out.rawStream);  // MG-3912
            JsonArray unsaved;  // MG-3930: the files that could not be stored, with their text
            const auto store = [&](const std::string& file, const std::string& bytes) {
                if (saveText(dir / file, bytes).ok()) return;
                unsaved.push_back(Json(JsonObject{{"file", Json(file)}, {"text", Json(bytes)}}));
                tellStop(file);  // MG-4562
            };
            if (out.streamUnsaved || (!out.rawStream.empty() && !saveText(dir / "stream.jsonl", out.rawStream).ok())) {
                JsonArray lost;
                for (const auto& r : facts.replies) lost.push_back(Json(r.text));
                unsaved.push_back(Json(JsonObject{{"file", Json("stream.jsonl")}, {"replies", Json(std::move(lost))}}));
                tellStop("stream.jsonl");  // MG-4562
            }
            // MG-4562: the stop of MG-3930 is set the moment a file is known to be unsaved, under the start lock, so no other
            // job starts a send meanwhile (the record and the after-send usage reading come later). Its own event goes first.
            bool ownUnsavedStop = false;
            std::string ownFaultCode;  // MG-5006: the stop of this song's login, session or unknown failure, set before the after-send reading
            std::size_t unsavedTold = 0;
            const auto stopUnsavedNow = [&] {
                if (unsaved.size() == unsavedTold) return;
                std::lock_guard<std::mutex> lock(m);
                for (; unsavedTold < unsaved.size(); ++unsavedTold)
                    appendEvent(run, now(), "reply_unsaved", cell->number, attempt, "stopped", unsaved[unsavedTold]["file"].asString());
                if (halt.empty() || halt == "paused" || haltCode == "factory.model_limit" || (!ownFaultCode.empty() && haltCode == ownFaultCode)) {
                    halt = "stopped"; haltCode = "factory.reply_unsaved";
                    haltMessage = "cell " + std::to_string(cell->number) + ": " + unsaved.front()["file"].asString() +
                                  " could not be stored; its text is in the attempt's record.json; the run stops";
                    ownUnsavedStop = true;
                }
            };
            stopUnsavedNow();
            StructuredResponse& resp = out.response;
            // MG-5006: a call that was ended early (time limit, continued reply) still tells which session it had. A pause by Offline stays.
            const Json& identitySeen = out.identity;  // read only: never adds a key
            const Json& streamSeen = identitySeen["cell"]["stream"];
            const std::string authSeen = streamSeen["auth_source"].asString();
            const bool ran = resp.failure.requestLeft;  // MG-3020: a clearer failure below keeps what is known about the start
            const bool keyToo = !authSeen.empty() && authSeen != "none";
            if (const std::string seen = streamSeen["failure_code"].asString();
                !resp.ok && (sessionFault(seen) || seen == "cli.model_swap") && resp.failure.code != seen && !networkHolds(resp.failure.code))
                resp.failure = makeFailure(FailureKind::PolicyRefused, seen,
                                           (seen == "cli.api_key_source" ? std::string("the CLI authenticated with an API key source, not the subscription")
                                            : seen == "cli.model_swap"   ? std::string("the CLI served a model other than the approved one")
                                                                         : "the cell is void (rule " + streamSeen["void_rule"].asString() + ")" + voidRuleWords(streamSeen["void_rule"].asString())) +
                                               "; the call also ended with " + resp.failure.code + ": " + resp.failure.message);
            // An error class that no rule knows is no fault of one song: a code of its own, so that the batch stops.
            if (resp.failure.code == "cli.uncertain" && !streamSeen["unknown_error_class"].asString().empty())
                resp.failure = makeFailure(FailureKind::ServerError, "cli.unknown_error", resp.failure.message);
            // FR-019: Claude Code gave up at the output limit. The text that came is part of a song at most.
            bool limitReached = !resp.ok && facts.outputLimitError && resp.failure.code == "cli.error_result";
            if (limitReached) {
                resp.stopReason = StopReason::MaxTokens;
                resp.text.clear();
                for (const auto& r : facts.replies)
                    if (!r.text.empty()) resp.text = r.text;
                rec["limit_reached"] = Json(JsonObject{{"replies", Json(static_cast<std::int64_t>(facts.replies.size()))},
                                                       {"output_tokens", facts.outputTokens ? Json(*facts.outputTokens) : Json()},
                                                       {"text", Json(!resp.text.empty())},
                                                       {"message", Json(facts.errorText)}});
            }
            // MG-4745: the factory ended the program at a continuation, and the cell's record of its stream names the usage limit that
            // refused it: the limit is the outcome. Any other ending keeps its name and has no limit in the record.
            if (resp.failure.code == "cli.continued" && out.limit["kind"].isString() && !out.limit["kind"].asString().empty())
                resp.failure = cliLimitFailure(cliLimitFromJson(out.limit));
            const bool limitSeen = !out.limit.isNull() && !usageLimitCode(resp.failure.code);  // the texts are kept all the same, below
            if (limitSeen) out.limit = Json();
            // MG-4119: Claude's safety check comes before every continuation and output-limit rule. Claude Code's own second
            // try is let finish; its answer is held for a person (factory.safety_retried).
            // Research's ruling (2026-12-22) on an answer after Claude Code's own retry: held when the arm allows no
            // continuation, or when model text came before the stop (the second try may repeat or skip something); else it
            // is an answer with a mark (stops, retries, category) under the usual join checks, accepted by no person.
            if (!resp.ok && ran) resp.failure.requestLeft = true;
            const bool safetyStopped = resp.failure.code == "cli.safety_stop" || (!resp.ok && facts.safetyStop && !facts.otherModel && !sessionFault(resp.failure.code) &&
                                        streamSeen["failure_code"].asString() != "cli.model_swap");
            const bool afterRetry = !safetyStopped && resp.ok && facts.refusalRetries > 0;
            const bool safetyRetried = afterRetry && (!arm.allowContinuation || facts.textBeforeRetry);
            const bool retryLimit = limitReached && facts.refusalRetries > 0;  // FR-018: the second try met the output maximum
            const std::vector<std::string> signs =
                safetyStopped || safetyRetried ? std::vector<std::string>{} : continuationSigns(facts, resp, arm.maxTokens);
            if (!signs.empty()) {
                rec["continued"] = Json(true);  // a plain mark for every report
                rec["continuation"] = continuationJson(facts, signs, resp, arm);
                if (limitReached && !arm.allowContinuation) {  // Claude Code came to its own end before the factory could end it: the same answer
                    limitReached = false;
                    resp.failure = makeFailure(FailureKind::LimitExceeded, "cli.continued", "Claude Code continued the reply past the output limit");
                    resp.failure.requestLeft = true;  // MG-3020
                }
                for (std::size_t i = 0; i < facts.replies.size(); ++i)
                    if (!facts.replies[i].text.empty())
                        store("reply-" + std::to_string(i + 1) + ".txt", facts.replies[i].text);
            }
            const std::string retriedNext = std::string("Claude's safety check stopped the first answer and Claude Code tried again by itself") +
                                            (facts.textBeforeRetry ? "; text came before the stop, so the second try may repeat or skip something" : "") +
                                            "; read reply.txt, then accept it with factory accept-retry --cell " + std::to_string(cell->number) +
                                            " --author NAME --reply-sha256 SHA, or leave the song out";
            const bool reachedModel = out.reachedModel.value_or(!resp.model.empty() || resp.usage.reported);  // MG-3526, MG-3719
            Outcome oc = safetyStopped   ? Outcome{"safety_stop", "held", "", kSafetyStopNext}
                               : safetyRetried ? Outcome{"safety_retried", "held", "", retriedNext}
                               : retryLimit
                                   ? Outcome{"safety_retry_limit_reached", "held", "",
                                             "Claude's safety check stopped the first answer, Claude Code tried again by itself, and the second try "
                                             "reached the output limit; the text that came is in reply.txt and is not a song. Write the brief "
                                             "differently in a new plan, or leave this song out."}
                               : limitReached
                                   ? Outcome{"limit_reached", "failed", "",
                                             std::string(resp.text.empty() ? "no text came" : "the text that came is in reply.txt; it is not a song") +
                                                 "; the same settings may well end the same way, so choose a lower effort" +
                                                 (arm.effort.empty() ? std::string() : " than " + arm.effort) + " in a new arm"}
                                   : classify(resp, cell->number, !signs.empty() && !arm.allowContinuation, reachedModel, facts.stopReasonInferred);
            if (const std::string no = "nothing was sent"; !out.reachedModel && !reachedModel && !resp.ok && (oc.cls == "offline" || oc.cls == "ended_now" || oc.cls == "other") &&
                                                          oc.nextAction.rfind(no, 0) == 0)
                oc.nextAction = "it isn't known whether the song was sent" + oc.nextAction.substr(std::min(oc.nextAction.find(';'), oc.nextAction.size()));  // the route doesn't say so
            if (!oc.runEffect.empty()) tellStop(resp.failure.code);  // MG-4562: the halt follows below, under the lock
            // MG-5006: no other job starts a song while this one's reading and record are still to come. The message is written below.
            if (oc.cls == "other" && oc.runEffect == "stop") {
                std::lock_guard<std::mutex> lock(m);
                if (halt.empty() || halt == "paused") {
                    ownFaultCode = batchFaultRunCode(resp.failure.code);
                    halt = "stopped"; haltCode = ownFaultCode;
                    haltMessage = "cell " + std::to_string(cell->number) + ": " + resp.failure.message + "; the run stops";
                }
            }
            std::string state = oc.state, code;
            std::string text = resp.text;
            if (text.empty() && oc.cls == "continued")  // MG-3912: the process was ended before a result line
                for (const auto& r : facts.replies)
                    if (!r.text.empty()) text = r.text;
            auto keepReply = [&] {  // the reply text as it came, its sha256 and its number of turns
                store("reply.txt", text);
                rec["reply_sha256"] = Json(sha256Hex(text));
                std::vector<std::string> turns = out.turns.empty() && !out.rawStream.empty() ? assistantTurnTexts(out.rawStream) : out.turns;
                rec["turns"] = Json(static_cast<std::int64_t>(std::max<std::size_t>(turns.size(), 1)));
                return turns;
            };
            if (oc.cls == "safety_stop" || oc.cls == "safety_retried") {  // MG-4119: never joined; no halt and no error key
                Json block = safetyStopJson(facts);
                if (block.isNull())  // a route without a stream: the code alone names the stop
                    block = Json(JsonObject{{"stopped", Json(true)}, {"category", Json("unknown")}, {"stop_reason", Json("refusal")},
                                            {"terminal_reason", Json("")}, {"safety_stops", Json()}, {"retries", Json(0)}});
                if (oc.cls == "safety_stop") {
                    code = "cli.safety_stop";
                    rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(FailureKind::Refusal))}, {"code", Json(code)},
                                                     {"message", Json(kCliSafetyStopWords)}});
                    text.clear();  // the model text that came before the stop, if any; Claude Code's own words are no reply
                    for (const auto& r : facts.replies)
                        if (!r.text.empty()) text = r.text;
                    if (!text.empty()) (void)keepReply();
                    block["text_kept"] = Json(!text.empty());
                    block["incomplete"] = Json(!text.empty());
                } else {
                    code = "factory.safety_retried";
                    rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(FailureKind::None))}, {"code", Json(code)},
                                                     {"message", Json("the answer came from Claude Code's own second try after Claude's safety "
                                                                      "check stopped the first; it counts only after a person accepts it")}});
                    (void)keepReply();
                    block["text_kept"] = Json(true);
                    block["incomplete"] = Json(false);
                    block["text_before_stop"] = Json(facts.textBeforeRetry);
                    block["also_continued"] = Json(facts.synthetic);  // then reply.txt is only the last part; accept-retry refuses
                }
                rec["safety_stop"] = block;
            } else if (oc.cls == "safety_retry_limit_reached") {  // FR-018: both reasons are named
                code = "factory.safety_retry_limit_reached";
                rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(resp.failure.kind))}, {"code", Json(code)},
                                                 {"message", Json("Claude's safety check stopped the first answer; the second try of Claude Code "
                                                                  "reached the output limit after " + std::to_string(facts.replies.size()) + " replies")}});
                if (!text.empty()) (void)keepReply();
                Json block = safetyStopJson(facts);
                block["text_kept"] = Json(!text.empty());
                block["incomplete"] = Json(!text.empty());
                block["text_before_stop"] = Json(facts.textBeforeRetry);
                rec["safety_stop"] = block;
            } else if (oc.cls == "truncated") {  // MG-3912: part of a song, kept to read; its turns are not joined
                code = "factory.reply_truncated";
                rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(resp.failure.kind))}, {"code", Json(code)},
                                                 {"message", Json("the reply was cut off at the output limit; it is not a finished song")}});
                if (!text.empty()) (void)keepReply();
            } else if (limitReached) {
                code = "factory.reply_limit_reached";
                rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(resp.failure.kind))}, {"code", Json(code)},
                                                 {"message", Json("the output limit was reached after " + std::to_string(facts.replies.size()) +
                                                                  (facts.replies.size() == 1 ? " reply" : " replies") +
                                                                  (facts.outputTokens ? " and " + std::to_string(*facts.outputTokens) + " output tokens" : std::string()) +
                                                                  (text.empty() ? "; no text came" : "; only part of a text came"))}});
                if (!text.empty()) (void)keepReply();
            } else if (oc.cls == "continued") {
                code = "factory.cli_continued";
                rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(resp.failure.kind))}, {"code", Json(code)},
                                                 {"message", Json("Claude Code continued the reply past the output limit; this arm does "
                                                                  "not allow it")}});
                if (!text.empty()) (void)keepReply();
            } else if (oc.cls != "ok") {
                code = resp.failure.code.empty() ? (oc.cls == "malformed" ? std::string("factory.empty_reply") : oc.cls) : resp.failure.code;
                rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(resp.failure.kind))}, {"code", Json(code)},
                                                 {"message", Json(resp.failure.message)}});
                if (resp.failure.httpStatus > 0) rec["failure"]["http_status"] = Json(static_cast<std::int64_t>(resp.failure.httpStatus));
                const bool batchFault = oc.cls == "other" && oc.runEffect == "stop";  // MG-5006: the paid answer is kept to read, never as a song
                const bool endUnknown = code == "cli.malformed" || code == "cli.uncertain";  // MG-4409 amendment 001
                if (!out.limit.isNull() || limitSeen || batchFault || endUnknown) {  // MG-4047 FR-018: the text that came before a usage limit, kept and named incomplete
                    JsonArray files;
                    for (std::size_t i = 0; i < facts.replies.size(); ++i)
                        if (!facts.replies[i].text.empty()) {
                            const std::string file = "reply-" + std::to_string(i + 1) + ".txt";
                            if (signs.empty()) store(file, facts.replies[i].text);  // with signs it is stored above
                            files.push_back(Json(file));
                        }
                    if (endUnknown) {
                        oc.nextAction = uncertainNextAction(cell->number, keptReplyFiles(dir), false);
                        if (!files.empty()) rec["kept_files"] = Json(files);
                    } else if (!files.empty() && batchFault) rec["stopped_text"] = Json(JsonObject{{"files", Json(files)}});
                    else if (!files.empty() && limitSeen) {  // MG-4745: a time limit, say, after a usage limit was in the output
                        oc.nextAction += "." + keptFilesSentence(keptReplyFiles(dir));
                        rec["kept_files"] = Json(files);
                    }
                    else if (!files.empty()) rec["limit_text"] = Json(JsonObject{{"incomplete", Json(true)}, {"files", Json(files)}});
                }
            } else {
                const std::vector<std::string> turns = keepReply();
                const std::string replySha = rec["reply_sha256"].asString();
                // MG-3912: the texts of an allowed continuation are joined only when that needs no guess
                Join j = !signs.empty() ? joinContinued(facts.replies, dialect) : turns.size() > 1 ? joinTurns(turns) : Join{};
                if (!signs.empty()) {
                    rec["continuation"]["rule"] = Json(j.rule);
                    JsonArray aside;
                    for (int n : j.setAside) aside.push_back(Json(n));
                    if (!aside.empty()) rec["continuation"]["set_aside"] = Json(std::move(aside));
                    j.joined = j.joined || (j.resolved && j.text != text);  // the result line held only a part of the last reply
                } else if (j.rule == "restart") {  // MG-4199 FR-005: a run without allow_continuation has no continuation part
                    JsonArray aside;
                    for (int n : j.setAside) aside.push_back(Json(n));
                    rec["restart"] = Json(JsonObject{{"set_aside", Json(std::move(aside))}});
                    j.joined = j.text != text;
                }
                if (j.resolved && j.joined)  // MG-3912 FR-030: a joined text that cannot be read as a chart is held
                    if (const std::string why = joinedChartProblem(j, dialect); !why.empty()) {
                        j.resolved = false;
                        j.unresolvedNote = why;
                    }
                std::string heldByCheck;  // MG-4251: why a named check holds the joined song
                Json checks;              // what the checks found in a song that was put together from several texts
                if (j.resolved && j.joined && !j.seams.empty()) {
                    const JoinSigns looked = joinSigns(j, dialect);
                    JsonArray list;
                    for (const auto& s : looked.signs) {
                        const bool holds = std::find(arm.joinChecks.begin(), arm.joinChecks.end(), s.check) != arm.joinChecks.end();
                        if (holds) heldByCheck += (heldByCheck.empty() ? "a line may be missing or doubled at the cut (join check " : "; (join check ") + s.check + ", line " + std::to_string(s.line) + "): " + s.note;
                        list.push_back(Json(JsonObject{{"check", Json(s.check)}, {"line", Json(s.line)}, {"note", Json(s.note)}, {"held", Json(holds)}}));
                    }
                    const char* note = !looked.checked ? "not checked: the text does not read as a chart" : list.empty() ? "no sign of a lost line was found; some losses cannot be seen from the text alone" : "";
                    checks = Json(JsonObject{{"version", Json(kJoinChecksVersion)}, {"checked", Json(looked.checked)}, {"signs", Json(std::move(list))}});
                    if (*note) checks["note"] = Json(note);
                }
                if ((turns.size() > 1 || !signs.empty()) && (j.joined || !j.resolved)) {  // FR-011: flagged; the raw reply stays as it came
                    if (!j.resolved) {
                        state = "held";
                        code = "factory.seam_unresolved";
                        rec["joined"] = Json(JsonObject{{"resolved", Json(false)}, {"note", Json(j.unresolvedNote)}});
                    } else {
                        const std::string file = heldByCheck.empty() ? "joined.txt" : "joined-held.txt";
                        store(file, j.text);
                        JsonArray seams;
                        for (const auto& s : j.seams) {
                            Json seam(JsonObject{{"kind", Json(s.kind)}, {"note", Json(s.note)}});
                            if (s.line > 0) seam["line"] = Json(s.line);
                            if (!s.removed.empty()) seam["removed"] = Json(s.removed);
                            if (!s.reading.empty()) {  // MG-4182: a seam inside a line decided by the two readings
                                seam["reading"] = Json(s.reading);
                                seam["reason"] = Json(s.reason);
                                seam["before"] = Json(s.before);
                                seam["after"] = Json(s.after);
                            }
                            seams.push_back(std::move(seam));
                        }
                        if (!heldByCheck.empty()) {  // MG-4251: joined, and kept for a person to look at
                            state = "held";
                            code = "factory.seam_unresolved";
                            rec["joined"] = Json(JsonObject{{"resolved", Json(false)}, {"note", Json(heldByCheck)},
                                                            {"held_text", Json(JsonObject{{"file", Json(file)}, {"sha256", Json(sha256Hex(j.text))}, {"seams", Json(seams)}})}});
                        } else {
                            rec["joined"] = Json(JsonObject{{"resolved", Json(true)}, {"sha256", Json(sha256Hex(j.text))},
                                                            {"parent_sha256", Json(replySha)}, {"seams", Json(seams)},
                                                            {"actor", Json(actor)}});
                            if (j.barRule) rec["joined"]["bar_rule"] = Json(true);
                        }
                    }
                    if (!checks.isNull()) rec["joined"]["checks"] = checks;
                    if (j.barRuleVersion > 0) rec["joined"]["bar_rule_version"] = Json(j.barRuleVersion);  // MG-4250
                }
            }
            if (afterRetry && !safetyRetried) {  // an answer with a mark; its own group in every comparison of arms
                Json block = safetyStopJson(facts);
                block["text_before_stop"] = Json(false);
                rec["safety_stop"] = block;
            }
            if (!unsaved.empty()) rec["unsaved"] = Json(unsaved);
            const bool heldUnsaved = !unsaved.empty() && (state == "replied" || state == "held");  // MG-3912 FR-020
            if (heldUnsaved) {
                state = "held";
                code = "factory.reply_unsaved";
                rec["failure"] = Json(JsonObject{{"kind", Json(failureKindName(FailureKind::None))}, {"code", Json(code)},
                                                 {"message", Json("the reply came, but the run folder did not take every file; the text is in this record (unsaved)")}});
            }
            if (!signs.empty() && oc.cls != "ok")
                rec["continuation"]["rule"] = Json(oc.cls == "continued" ? "not_allowed" : oc.cls == "truncated" ? "last_reply_cut_off" : limitReached ? "limit_reached" : "failed");
            rec["class"] = Json(oc.cls);
            // MG-4369: Claude Code's own repeats, on every route with a stream (absent = not measured); the names of the
            // person's own repeat variables that were not passed come from the route's cell record.
            const Json& sentIdentity = out.identity;  // read only: never adds a key to the identity
            if (out.facts || !out.rawStream.empty()) {
                const Json& cellRepeats = sentIdentity["cell"]["repeats"];
                std::vector<std::string> notPassed;
                if (cellRepeats["not_passed"].isArray())
                    for (const auto& n : cellRepeats["not_passed"].asArray()) notPassed.push_back(n.asString());
                rec["repeats"] = cliRepeatsJson(facts.repeatLines, notPassed);
            }
            if (resp.failure.code == "cli.network") {  // MG-4369: what had come back; whether it was processed is unknown
                const Json& n = sentIdentity["cell"]["stream"]["network"];
                rec["network"] = n.isObject() ? n : Json(JsonObject{{"processed", Json("unknown")}});
            }
            if (!out.limit.isNull()) {  // MG-4047: which limit, and when it resets
                rec["limit"] = out.limit;
                rec["limit_answers"] = Json(static_cast<std::int64_t>(facts.replies.size()));  // MG-4745: 0: refused before it answered
            }
            std::string limitText;  // MG-4745: the advice for a song that a usage limit stopped
            if (usageLimitCode(code)) {
                rec["code"] = Json(code);
                if (auto u = usageLimitOf(dir, rec, Json())) {
                    bool others = false;
                    {
                        std::lock_guard<std::mutex> lock(m);
                        others = next < work.size();
                    }
                    limitText = limitAdvice(*u, others, now());
                }
            }
            rec["next_action"] = Json(heldUnsaved ? "make room on the disk; the text is in this attempt's record.json (unsaved); factory rerun --cell " +
                                                         std::to_string(cell->number) + " sends the song again and is paid again"
                                      : state == "held" && oc.cls == "ok"
                                          ? (signs.empty() ? "read joined turns by hand or factory rerun --cell " : "read the seam, then factory accept-join --cell " + std::to_string(cell->number) + " or factory rerun --cell ") + std::to_string(cell->number)
                                          : !limitText.empty() ? limitText : oc.nextAction);
            const std::int64_t ended = now();
            rec["state"] = Json(state);
            rec["code"] = Json(code);
            rec["provider"] = Json(resp.providerName);
            rec["model_served"] = Json(resp.model);
            rec["model_pinned"] = Json(arm.model);  // MG-3798
            if (aliasArm) {  // MG-3909: the alias and the model that answered (fixed-id records gain nothing)
                rec["model_alias"] = Json(arm.modelAlias);
                rec["model_resolved"] = Json(resp.model);
                if (resp.ok && !resp.model.empty()) {
                    {
                        std::lock_guard<std::mutex> seen(seenMutex);
                        if (modelSeen.empty()) modelSeen = resp.model;
                        else if (modelSeen != resp.model) tellStop("model");  // MG-4562: the halt follows below
                    }
                    std::lock_guard<std::mutex> lock(m);
                    rec["model_counted"] = Json(true);  // MG-3909 FR-016: model-resolved.json must exist from here on
                    const std::string current = modelState["model"].asString();
                    if (current.empty()) {
                        modelState["model"] = Json(resp.model);
                        modelState["since"] = Json(JsonObject{{"cell", Json(cell->number)}, {"attempt", Json(attempt)}});
                        saveModelState();
                    } else if (current != resp.model) {
                        rec["model_boundary"] = Json(JsonObject{{"from", Json(current)}, {"to", Json(resp.model)}});
                        bool known = false;
                        const Json pending = pendingOf(modelState);
                        for (const auto& b : pending.asArray()) known = known || b["to"].asString() == resp.model;
                        if (!known) {
                            const std::int64_t at = now();
                            JsonArray bs = modelState["boundaries"].asArray();
                            bs.push_back(Json(JsonObject{{"from", Json(current)}, {"to", Json(resp.model)}, {"cell", Json(cell->number)},
                                                         {"attempt", Json(attempt)}, {"at", Json(at)}, {"at_utc", Json(iso(at))},
                                                         {"accepted_at", Json()}, {"accepted_at_utc", Json()}}));
                            modelState["boundaries"] = Json(std::move(bs));
                            saveModelState();
                            appendEvent(run, at, "model_boundary", cell->number, attempt, "paused", current + " -> " + resp.model);
                        }
                        if (halt.empty() || halt == "paused") {
                            halt = "paused"; haltCode = kModelChangedCode;
                            haltMessage = "cell " + std::to_string(cell->number) + " was answered by " + resp.model + ", not " + current +
                                          " (alias " + arm.modelAlias + "); the run pauses; nothing is resent; read the cells and "
                                          "approve again with `factory consent --run DIR --plan-sha256 SHA`";
                        }
                    }
                }
            }
            rec["stop_reason"] = Json(stopReasonName(resp.stopReason));
            JsonObject usageBlock{{"reported", Json(resp.usage.reported)}, {"input_tokens", Json(resp.usage.inputTokens)},
                                  {"output_tokens", Json(resp.usage.outputTokens)}};
            // MG-1378 FR-001: the reasoning share only when the provider gave a breakdown of a reported usage (never 0 for "not
            // given"); a negative number is no count, so it is left out and shows as missing.
            if (resp.usage.reported && resp.usage.reasoningReported && resp.usage.reasoningTokens >= 0)
                usageBlock["reasoning_tokens"] = Json(resp.usage.reasoningTokens);
            // MG-4563: the cached input stands beside input_tokens, only when there is some
            if (resp.usage.reported && resp.usage.cacheCreationInputTokens > 0) usageBlock["cache_creation_input_tokens"] = Json(resp.usage.cacheCreationInputTokens);
            if (resp.usage.reported && resp.usage.cacheReadInputTokens > 0) usageBlock["cache_read_input_tokens"] = Json(resp.usage.cacheReadInputTokens);
            rec["usage"] = Json(std::move(usageBlock));
            if (!out.identity.isNull()) rec["send_identity"] = out.identity;
            // amendment 002; MG-4261: one reading for cost_usd_eq and the bench part; what isn't an amount counts as not reported
            const std::optional<double> reportedUsd = out.costUsdEq && std::isfinite(*out.costUsdEq) && *out.costUsdEq >= 0 ? out.costUsdEq : std::nullopt;
            rec["cost_usd_eq"] = reportedUsd ? Json(*reportedUsd) : Json();
            rec["ended_at"] = Json(ended);
            rec["ended_at_utc"] = Json(iso(ended));
            stopUnsavedNow();  // MG-4562 FR-007: every file of the reply is stored by now; before the after-send reading
            bool settled = true;
            std::optional<UsageReading> after;
            std::optional<Stop> gone;  // MG-4672: the approval ended while the song was made; the song keeps its record
            // MG-3675 FR-004: settle the budget receipt with an after-send reading. MG-4462: a song held by the stored usage hold
            // started nothing, so no reading follows it.
            if (rt.usesSubscriptionGuard() && !usageHoldCode(resp.failure.code) && resp.failure.code != kRunStoppingCode) {
                // MG-3929: the reply's own rate-limit event first (no usage read), else a reading as before.
                // The Claude Code route writes the stream itself (stream.jsonl in the attempt folder) and leaves rawStream empty.
                if (opt.usageFromReply) {
                    std::string stream = out.rawStream;
                    if (stream.empty())
                        if (auto t = platform::readLimited(dir / "stream.jsonl", std::size_t{64} << 20); t.ok()) stream = t.value();
                    if (!stream.empty()) {
                        try { after = opt.usageFromReply(stream); } catch (...) { after.reset(); }
                    }
                }
                // MG-4573 (ruling 356): a reply reading without a five-hour figure (and not a refusal) is no after reading for the
                // estimate: one full usage report follows the song (weekly: the larger figure; the reply's refusal flags kept)
                if (after && !after->fiveHourReported && !after->fiveHourRejected && !after->weeklyRejected && opt.usageFull) {
                    std::optional<UsageReading> full = askUsage([&] { return opt.usageFull(ended); }, gone);
                    if (full && validateUsageReading(*full).ok() && full->fiveHourReported) {
                        if (after->weeklyReported && (!full->weeklyReported || after->weeklyPercent > full->weeklyPercent)) {
                            full->weeklyPercent = after->weeklyPercent;
                            full->weeklyReported = true;
                        }
                        after = full;
                    }
                }
                if (!after && opt.usageFull) {  // ruling 356: no shared reading from before this song's end
                    after = askUsage([&] { return opt.usageFull(ended); }, gone);
                } else if (!after && opt.usage) {  // the typed-in reading never settles: it is not valid after a send
                    after = askUsage(opt.usage, gone);
                }
                settled = after && validateUsageReading(*after).ok();
                Json b = rec["budget"];
                b["usage_after"] = settled ? readingJson(*after) : Json();
                b["settled"] = Json(settled);
                if (settled) b["usage_after_source"] = Json(after->source);  // MG-3929
                rec["budget"] = b;
            }
            // MG-5375 FR-004: 0 only when the route says that its program never started. When it doesn't know, the worst case stays.
            const bool neverStarted = !resp.ok && !out.reachedModel.value_or(true) && failedBeforeSending(resp.failure) && out.rawStream.empty() &&
                                      !resp.usage.reported && !out.costUsdEq && resp.model.empty();
            if (heldBack || neverStarted) {  // MG-5245 FR-017: it never started, so nothing is kept back for it
                rec["sent"] = Json(false);
                rec["cost_usd_eq"] = Json(0);
                rec["budget"]["settled"] = Json(true);
            }
            rec["bench"] = benchPart(arm, rt.name(), routeIdentity["cli_version"].asString(arm.cliVersion), opt.programSha256, heldUnsaved ? "failed" : state,
                                     oc.cls, reportedUsd, reachedModel);
            if (!signs.empty()) rec["bench"]["continued"] = Json(true);  // MG-3912
            if (rec.contains("safety_stop")) rec["bench"]["safety_stop"] = Json(true);  // MG-4119: stopped once, whatever the second try did
            // MG-1373: a valid reply gets its receipt before the record is rewritten (never the prompt, the reply or a credential).
            bool receiptSaved = false;
            const Json& kept = rec;  // read only: [] on the record itself would add keys
            if (oc.cls == "ok" && !heldUnsaved && (state == "replied" || state == "held") && kept["reply_sha256"].isString()) {
                Json receipt(JsonObject{{"schema", Json(kReplyReceiptSchema)}, {"cell", Json(cell->number)}, {"attempt", Json(attempt)},
                                        {"request_sha256", kept["request_sha256"]}, {"reply_sha256", kept["reply_sha256"]},
                                        {"state", Json(state)}, {"route_actual", Json(rt.name())}, {"mock", Json(rt.isMock())},
                                        {"model_served", Json(resp.model)},
                                        {"usage", Json(JsonObject{{"reported", Json(resp.usage.reported)},
                                                                  {"input_tokens", Json(resp.usage.inputTokens)},
                                                                  {"output_tokens", Json(resp.usage.outputTokens)}})},
                                        {"written_at", Json(ended)}, {"written_at_utc", Json(iso(ended))}});
                if (!runId.empty()) receipt["run_id"] = Json(runId);
                if (kept["joined"]["resolved"].asBool(false) && kept["joined"]["sha256"].isString())
                    receipt["joined_sha256"] = kept["joined"]["sha256"];
                // MG-1373 amendment 001: what the song commands need when this record is never rewritten. The joined part holds lines of
                // the reply, so it has its own file, which the receipt names by its sha256.
                if (kept["joined"].isObject()) {
                    const std::string part = kept["joined"].dump(1) + "\n";
                    if (saveText(dir / kJoinedPartFile, part).ok()) receipt["joined_part_sha256"] = Json(sha256Hex(part));
                }
                for (const char* key : kReceiptParts)
                    if (!kept[key].isNull()) receipt[key] = kept[key];
                receiptSaved = !opt.failReceiptWrite && saveJson(dir / kReplyReceiptFile, receipt).ok();
                if (!receiptSaved) appendEvent(run, now(), "receipt_unsaved", cell->number, attempt, "sending", "factory.io");
            }
            const Status saved = writeRecord(dir / "record.json", rec);  // before display (FR-005)
            if (!saved.ok() || !settled) tellStop(saved.ok() ? "usage_after" : "record.json");  // MG-4562: the halt follows below
            std::lock_guard<std::mutex> lock(m);
            --going;  // MG-4573: an ended song reserves nothing, settled or not
            ++endings;
            if (!heldBack) lastEnded = std::max(lastEnded, ended);  // ruling 356: a reading from before this no longer answers the check
            if (!resp.ok && !out.reachedModel.value_or(true)) --res.songsSent;  // MG-4810; not known counts as sent
            if (opt.control) --opt.control->going;  // MG-4852
            if (!saved.ok()) {
                halt = "stopped"; haltCode = saved.error().code;
                haltMessage = "the record could not be rewritten: " + saved.error().message;
                if (receiptSaved)  // MG-5245 FR-011
                    haltMessage += ". Claude's answer is saved and won't be sent for again." +
                                   (saved.error().message.find(platform::kHeldText) != std::string::npos ? kWhenFree : std::string(" Start the run again."));
            }
            appendEvent(run, ended, "end", cell->number, attempt, state, code);
            (void)writeStatusTsv(run, true);
            if (opt.print)
                opt.print(Json(JsonObject{{"cell", Json(cell->number)}, {"attempt", Json(attempt)}, {"state", Json(state)},
                                          {"code", Json(code)}}).dump());
            // A spend stop outranks a pause another worker set meanwhile (a used-up reading, a cap): the run stops.
            // MG-4562 FR-005: this cell's own early unsaved stop gives way to its weekly, credit or login stop; every other branch
            // (the pauses, a model limit, the Claude check, another spend refusal) leaves factory.reply_unsaved in place (MG-3930).
            const bool unsavedOwn = ownUnsavedStop && halt == "stopped" && haltCode == "factory.reply_unsaved";
            const bool batchFault = oc.cls == "other" && oc.runEffect == "stop";
            const bool faultOwn = !ownFaultCode.empty() && halt == "stopped" && haltCode == ownFaultCode;
            // MG-5006: the run has stopped for another reason already; what this song showed is said too.
            if (batchFault && halt == "stopped" && !faultOwn) {
                alsoShowed += alsoShowedText(".", cell->number, resp.failure.message);  // behind batchFaultMessage, which ends with a full stop
                if (haltMessage == gateMessage)  // said once the songs sent before have been put in (MG-4810)
                    gateAlso += alsoShowedText(gateAlso.empty() ? haltMessage : gateAlso, cell->number, resp.failure.message);
                else haltMessage += alsoShowedText(haltMessage, cell->number, resp.failure.message);
            }
            const std::string keptHalt = halt, keptCode = haltCode, keptMessage = haltMessage;
            if (!oc.runEffect.empty() && (halt.empty() || (halt == "paused" && oc.runEffect != "pause") || unsavedOwn || faultOwn)) {
                const std::string at = "cell " + std::to_string(cell->number) + ": " + resp.failure.message;
                const std::string stays = "; the cell stays open and is sent again only by factory rerun";
                const std::string waits = "; the cell stays open. " + limitText;  // MG-4745
                const bool loginLimit = code == "cli.usage_limit" || code == "cli.session_limit" || code == "cli.weekly_limit";
                const bool more = next < work.size();  // MG-3910: with no song left to send there is nothing to wait for
                const bool mayWait = canWait && more && loginLimit && !unsavedOwn;  // MG-4562: an unsaved reply stops the run; no wait
                if (mayWait && settled && !reachedLimit(*after, arm).empty()) {
                    if (halt.empty()) reachLimit(*after);  // MG-3910: this cell stays refused; the wait is for the others
                } else if (mayWait && !settled && !(after && after->neverAskAgain)) {
                    if (halt.empty()) figuresMissing(after);
                } else if (canWait && more && refusedLimitCode(code)) {  // MG-4858: at the last look; the wait is for the other songs
                    if (halt.empty()) reachRefusedLimit(Error{code, resp.failure.message}, std::nullopt);
                } else if (usageHoldCode(code)) {  // MG-4462: the stored usage hold, at either look; nothing was started
                    halt = usageHoldStops(code) ? "stopped" : "paused"; haltCode = code;
                    haltMessage = at + stays;
                } else if (networkHolds(code)) {  // MG-4227, MG-4279
                    halt = "paused"; haltCode = code;
                    haltMessage = at + "; the batch is paused and no further song was touched; start it again to go on with the songs that "
                                       "were not sent; this one is sent again only by factory rerun";
                    if (keyToo) haltMessage += ". It also used an API key. " + batchFaultAdvice("cli.api_key_source");  // MG-5006 FR-006
                } else if (code == "cli.session_limit") {  // MG-4047: the halt names the limit
                    halt = "paused"; haltCode = "factory.session_limit";
                    haltMessage = at + "; the run pauses" + waits;
                } else if (code == "cli.weekly_limit" || code == "cli.credit_limit") {
                    halt = "stopped"; haltCode = code == "cli.weekly_limit" ? "factory.weekly_limit" : "factory.credit_limit";
                    haltMessage = at + "; the run stops" + waits;
                } else if (code == "cli.model_limit") {
                    halt = "stopped"; haltCode = "factory.model_limit";
                    haltMessage = at + "; the run stops" + waits;
                    res.modelLimit = out.limit["model"].asString();
                    if (res.modelLimit.empty()) res.modelLimit = arm.model;
                } else if (code == "cli.login") {
                    halt = "stopped"; haltCode = "factory.login";
                    haltMessage = at + "; the run stops; log in again" + stays;
                } else if (code == "factory.argv_mismatch") {  // MG-4574: a pause, as consent.stale
                    argvChanged = true;
                    halt = "paused"; haltCode = code;
                    haltMessage = "cell " + std::to_string(cell->number) + ": " + resp.failure.message;
                } else if (code == "identity.write_failed") {  // MG-1228: nothing started; every later song would be refused the same way
                    halt = "stopped"; haltCode = "factory.call_log_unwritable";
                    haltMessage = at + "; the run stops" + stays;  // the message itself says that nothing was sent
                } else if (code == "cli.job_object") {  // MG-4698: ended before the request; the others wait
                    halt = "paused"; haltCode = "factory.job_object";
                    haltMessage = "Song " + std::to_string(cell->number) + ": " + asSentence(resp.failure.message) +
                                  " The batch pauses. Start it again to send the songs that are left. `factory rerun --cell " + std::to_string(cell->number) + "` sends this one.";
                } else if (claudeCheckRefused(code)) {  // MG-4116
                    halt = "stopped"; haltCode = "factory.claude_check";
                    haltMessage = at + "; the run stops" + stays;
                } else if (oc.cls == "other") {  // MG-5006: the next song would meet the same, or nobody knows whether it would
                    halt = "stopped";
                    haltCode = batchFaultRunCode(code);
                    BatchFault f;
                    f.cell = cell->number;
                    f.attempt = attempt;
                    f.code = code;
                    f.found = resp.failure.message;
                    f.folder = "cells/" + dir.parent_path().filename().generic_string() + "/" + dir.filename().generic_string();
                    if (rec.contains("stopped_text"))
                        for (const auto& file : rec["stopped_text"]["files"].asArray()) f.files.push_back(file.asString());
                    f.keyToo = keyToo;
                    f.reached = out.reachedModel.value_or(true);
                    haltMessage = batchFaultMessage(f);
                    haltMessage += alsoShowed;  // another song ended between this one's early stop and this line
                } else if (code == "cli.network") {  // MG-4369: paused like a rate limit; this cell is never sent again by itself
                    halt = "paused"; haltCode = "factory.network";
                    haltMessage = at + "; the run pauses; start it again to go on with the songs that were not sent" + stays +
                                  " (it may have been processed, so sending it again can cost again)";
                } else if (code == "cli.overload") {
                    halt = "paused"; haltCode = "factory.overload";
                    haltMessage = at + "; the run pauses; run again later" + stays;
                } else if (oc.runEffect == "pause") {
                    halt = "paused"; haltCode = "factory.rate_limited";
                    haltMessage = "cell " + std::to_string(cell->number) + " was rate limited" + (code == "cli.rate_limited" ? "; " + resp.failure.message : std::string()) +
                                  "; the run pauses (no switch)";
                } else {
                    halt = "stopped"; haltCode = "factory.spend_refusal";
                    haltMessage = "cell " + std::to_string(cell->number) + ": " + code + ": the run stops" + (limitText.empty() ? std::string() : waits);
                    if (code == "cli.usage_limit")  // MG-5006 says which song and why; MG-4745 says what to do, and never names a rerun
                        haltMessage = "Song " + std::to_string(cell->number) +
                                      ": Claude Code refused this song because of a usage limit and did not say clearly which one. The batch stops. " + limitText;
                }
            }
            // MG-4562 FR-005 (README.md:1162-1163): only a weekly, credit or login stop keeps its own code over the early unsaved stop.
            if (unsavedOwn && !(halt == "stopped" && (haltCode == "factory.weekly_limit" || haltCode == "factory.credit_limit" || haltCode == "factory.login"))) {
                halt = keptHalt; haltCode = keptCode; haltMessage = keptMessage;
            }
            // MG-3930: no further paid send into this folder. After a model limit an interleave would go on with other arms.
            if (!unsaved.empty() && (halt.empty() || halt == "paused" || haltCode == "factory.model_limit")) {
                halt = "stopped"; haltCode = "factory.reply_unsaved";
                haltMessage = "cell " + std::to_string(cell->number) + ": " + unsaved.front()["file"].asString() +
                              " could not be stored; its text is in the attempt's record.json; the run stops";
            }
            // MG-4047: the same unknown error twice in a row is no accident of one cell; a new wording never fails a whole plan.
            // MG-5006 FR-011: an error during execution and a call that wrote nothing count in the same way.
            const bool keyed = code == "cli.error_result" || code == "cli.execution_error" || code == "cli.uncertain" || code == "cli.malformed";
            const std::string errorKey = keyed ? out.errorKey : std::string();
            if (!errorKey.empty() && errorKey == res.errorKey && halt.empty()) {
                halt = "stopped"; haltCode = "factory.repeated_error";
                haltMessage = "cell " + std::to_string(cell->number) + " ended with the same unknown error as the cell before it; the run stops; "
                              "read stream.jsonl in the attempt folder, then rerun the failed cells";
            }
            res.errorKey = errorKey;
            if (code == "cli.ended_now" && halt != "stopped") {  // MG-4848: the person ended the run, also when no song is left
                halt = "stopped"; haltCode = "factory.stop_asked"; haltMessage = "you ended the run";
            }
            if (!settled) {
                appendEvent(run, now(), "unsettled", cell->number, attempt, "paused", "factory.usage_unsettled");
                if (halt.empty() && opt.control && opt.control->stop) {
                    (void)stops(toldToStop());  // MG-4848: Stop ends the run; the next start reads the usage anew
                } else if (gone && (halt.empty() || shouldWait())) {  // MG-4672: no reading and no wait without the approval
                    waitCause.clear();
                    (void)stops(gone);
                    gateMessage = haltMessage;  // MG-4810: names the songs that were sent
                } else if (halt.empty() && next < work.size() && routeHolds()) {  // MG-4227: Offline, so no reading could be taken
                } else if (canWait && next < work.size() && !(after && after->neverAskAgain)) {  // MG-3910: the run waits until the figures are back
                    if (halt.empty()) figuresMissing(after);
                } else if (halt.empty() || shouldWait()) {
                    halt = "paused"; haltCode = "factory.usage_unsettled";
                    haltMessage = "cell " + std::to_string(cell->number) + ": no after-send usage reading settled its budget; enter a "
                                  "reading with `factory usage`, then run again";
                }
            }
            if (heldBack) {  // MG-5245 FR-017
                --res.sends;
                if (lastSend == started) lastSend = sendBefore;
                bool gateWords = haltMessage == gateMessage;
                if (booked.end && halt.empty()) gateWords = stops(booked.end);
                if (booked.tooLate || !booked.back.empty() || (booked.end && haltCode == booked.end->code)) {
                    if (haltMessage.empty() || haltMessage.back() != '.') haltMessage += '.';
                    haltMessage += " Song " + std::to_string(cell->number) + " was not sent. Make it with Rerun, or with factory rerun --cell " +
                                   std::to_string(cell->number) + ".";
                    if (gateWords) gateMessage = haltMessage;  // MG-4810: the songs sent before are still put in
                }
            }
            // MG-4562 FR-009: the last song was booked and not started, so no look() follows that would name the reason: it is asked here.
            if (code == kRunStoppingCode && halt.empty() && next >= work.size() && (stops(toldToStop()) || stops(consentGone())))
                gateMessage = haltMessage;  // MG-4810: this reason too names the songs that were sent before
            {   // MG-5223: every stop that follows from this song is set; still under m
                std::lock_guard<std::mutex> last(closingMutex);
                closing.erase(cell->number);
            }
            closed.notify_all();
        }
    };
    auto sendRound = [&] {
        stopComing = false;  // MG-4562: no worker runs; the halt that followed it was a wait that has ended
        const int n = std::min<int>(opt.jobs, static_cast<int>(std::max<std::size_t>(work.size(), 1)));
        std::vector<std::thread> threads;
        for (int i = 0; i < n; ++i) threads.emplace_back(worker);
        for (auto& t : threads) t.join();
        // MG-4810: a song still going at the halt may yet turn out not to have left. Another song's own reason keeps its words.
        if (!halt.empty() && haltMessage == gateMessage) haltMessage = withSongsSent(haltMessage, opt.songsSentBefore + res.songsSent) + gateAlso;
    };

    // MG-3910: waits until usage is under both limits. True: go on with the unsent cells. False: halt says why not. Only
    // the runner's own thread is here (every worker has ended), so nothing is sent while it waits.
    auto waitForReset = [&]() -> bool {
        const std::int64_t since = now(), until = since + opt.resetMaxWaitSeconds;
        // MG-4047: usage is not read before a session limit's own reset time
        // One interval later, or at the time that the reader named; an earlier question would only get the same answer.
        const auto oneLater = [&](std::int64_t from) { return askAgainAt > from ? askAgainAt : from + opt.resetPollSeconds; };
        std::int64_t nextPoll = std::max({oneLater(since), opt.holdUntil, sessionLimitUntil(run, since)});
        const std::string before = limitReading ? figures(*limitReading) : std::string("unknown");
        std::optional<UsageReading> last = limitReading;  // empty while the figures are missing
        double waited = 0;  // MG-5245: seconds for the lock, in this wait
        int polls = 0, missing = haltCode == "factory.usage_unknown" ? 1 : 0;
        const std::string every = opt.resetPollSeconds % 60 == 0 ? std::to_string(opt.resetPollSeconds / 60) + " minutes"
                                                                 : std::to_string(opt.resetPollSeconds) + " seconds";
        std::string message = "; nothing is sent while the run waits for the reset. The usage report is read every " + every + " until " +
                              iso(until) + " at the latest";
        if (auto c = loadJson(approvalFile(run))) {  // FR-012
            const std::int64_t ends = (*c)["accepted_at"].asInt(0) + opt.consentMaxAgeSeconds;
            if (ends < until)
                message += ". The consent holds until " + iso(ends) + "; approve the same plan again with `factory consent` if the "
                           "reset comes later";
        }
        auto show = [&] {
            (void)saveJson(run / "status.json",
                           Json(JsonObject{{"state", Json("paused")}, {"code", Json(haltCode)}, {"message", Json(haltMessage + message)},
                                           {"updated_at", Json(now())}, {"attended", Json(opt.attended)},
                                           {"waiting", Json(JsonObject{{"since", Json(since)}, {"since_utc", Json(iso(since))},
                                                                       {"next_poll_at", Json(nextPoll)}, {"next_poll_at_utc", Json(iso(nextPoll))},
                                                                       {"until", Json(until)}, {"until_utc", Json(iso(until))},
                                                                       {"polls", Json(polls)}, {"figures_missing", Json(missing)},
                                                                       {"five_hour_percent", last && last->fiveHourReported ? Json(last->fiveHourPercent) : Json()},
                                                                       {"weekly_percent", last && last->weeklyReported ? Json(last->weeklyPercent) : Json()}})}}));
        };
        auto end = [&](const char* state, const std::string& code, const std::string& why) {
            halt = state; haltCode = code; haltMessage = withSongsSent(why, opt.songsSentBefore + res.songsSent);
            appendEvent(run, now(), "reset_wait_end", 0, 0, state, code);
            return false;
        };
        auto present = [](const fs::path& p) {
            std::error_code ec;
            return fs::exists(p, ec);
        };
        auto heldBy = [&run](const char* mark) {  // MG-4852: as at the gate, a mark that can't be examined counts as present
            std::error_code ec;
            return fs::exists(run / mark, ec) || static_cast<bool>(ec);
        };
        appendEvent(run, since, "reset_wait", 0, 0, "paused", haltCode);
        show();
        if (opt.print) opt.print(Json(JsonObject{{"waiting", Json(haltCode)}, {"message", Json(haltMessage + message)}}).dump());
        while (true) {
            bool lockWaits = false;
            if (const auto stop = toldToStop(&lockWaits, waited)) return end(stop->state.c_str(), stop->code, stop->message);
            if (lockWaits) {  // MG-5245
                waitRound(waited, false);
                continue;
            }
            if (waited > 0) waitIsOver();
            waited = 0;
            const bool quiet = !opt.quietDir.empty() && (present(opt.quietDir / "QUIET") || present(opt.quietDir / "gate.lock"));
            if (!quiet && now() >= nextPoll) {
                std::optional<Stop> gone;  // MG-4672: taken back or run out during the wait: no reading, and the wait ends
                const std::optional<UsageReading> r = askUsage(opt.usage, gone);
                if (gone) {
                    if (!gone->event.empty()) appendEvent(run, now(), gone->event, 0, 0, gone->state, gone->detail);
                    return end(gone->state.c_str(), gone->code, gone->message);
                }
                ++polls;
                if (r && r->usingOverage) {  // MG-3929 FR-014: further sends could cost money; no figure overrules it
                    appendEvent(run, now(), "reset_poll", 0, 0, "paused", "extra_usage");
                    return end("stopped", "cli.usage.extra_usage", extraUsageText(*r) + "; the run stops");
                }
                if (!r || !validateUsageReading(*r).ok()) {
                    appendEvent(run, now(), "reset_poll", 0, 0, "paused", "no_reading");
                    if (!r || !r->neverAskAgain) {  // FR-015: still paused, asked again one interval later
                        ++missing;
                        last.reset();
                        figuresMissing(r);
                        nextPoll = oneLater(now());
                        show();
                        continue;
                    }
                    return end(  // FR-006: a refusal of the reader is never asked again
                        "paused", "factory.usage_unknown",
                               "no valid usage reading" + (r && !r->failureNote.empty() ? ": " + r->failureNote : std::string()) +
                                   "; the wait for the reset ended; no further usage reading is made; nothing was sent");
                }
                last = *r;
                missing = 0;
                appendEvent(run, now(), "reset_poll", 0, 0, "paused", figures(*last));
                nextPoll = now() + opt.resetPollSeconds;
                if (const Status s = lockAnswer(); !s.ok() && (s.error().code == "factory.runner_superseded" || s.error().code == "factory.runner_lost"))
                    continue;  // taken over during the reading: looked at again above; the gate asks the lock again before every song
                const HeadroomRefusal room = reachedLimit(*last, arm).empty() && next < work.size()
                                                 ? usageHeadroom(*last, usageEstimate(run, arm), arm, 0, work[next]->number)
                                                 : HeadroomRefusal{};  // MG-4573: under both limits, yet no room for one song
                if (room.wholeLimit) return end("paused", room.code, room.message);  // ruling 327: no reset can make room
                std::optional<Error> kept;  // MG-4858: a refused limit that this reading did not end; the gate asks every hold again
                try { kept = opt.usageHold ? opt.usageHold() : rt.usageHold(); } catch (...) { kept.reset(); }
                if (kept && !refusedLimitCode(kept->code)) kept.reset();
                if (reachedLimit(*last, arm).empty() && room.code.empty() && !kept) {
                    if (heldBy("STOP") || heldBy("PAUSE") || (opt.control && (opt.control->stop || opt.control->pause)))
                        continue;  // set during the reading: ended above
                    auto onDisk = loadJson(run / "run.json");  // FR-007: the plan and the consent, again
                    if (!onDisk || planSha256(*onDisk) != res.planSha256)
                        return end("paused", "factory.plan_changed",
                                   "usage has reset, but the recorded plan (run.json) is not the one this run started with; nothing was sent");
                    std::optional<Error> inUse;
                    const auto c = readApproval(run, inUse);
                    if (inUse) return end("paused", inUse->code, inUse->message);
                    std::string why = c ? consentStale(*c, res.planSha256, routeIdentity["cli_version"].asString(), opt.programSha256,
                                                       now(), opt.consentMaxAgeSeconds)
                                        : std::string("plan");
                    if (why.empty()) why = consentTakenBack(*c, run, opt.consentStore);  // MG-4365
                    if (!why.empty()) {
                        appendEvent(run, now(), "consent_stale", 0, 0, "paused", why);
                        return end("paused", "consent.stale",
                                   "usage has reset, but " + consentStaleMessage(why, "a send", ", then run again"));
                    }
                    if (const std::string other = arm.route == "cli" ? configDirDiffers(*c, configDir) : std::string(); !other.empty()) {
                        appendEvent(run, now(), "config_dir_changed", 0, 0, "paused", "");  // MG-3911
                        return end("paused", "factory.config_dir_changed", "usage has reset, but " + other);
                    }
                    if (auto bytes = platform::readLimited(approvalFile(run), std::size_t{1} << 20); bytes.ok())
                        consentReceipt = "consent:" + sha256Hex(bytes.value());  // FR-012: possibly approved again during the wait
                    appendEvent(run, now(), "reset_resume", 0, 0, "running",
                                "since=" + iso(since) + " before: " + before + " after: " + figures(*last));
                    (void)saveJson(run / "status.json", Json(JsonObject{{"state", Json("running")}, {"started_at", Json(now())},
                                                                        {"attended", Json(opt.attended)}}));
                    if (opt.print)
                        opt.print(Json(JsonObject{{"resumed", Json(true)},
                                                  {"message", Json("usage is under the limits (" + figures(*last) + "); going on with the unsent cells")}}).dump());
                    halt.clear(); haltCode.clear(); haltMessage.clear();
                    limitReading.reset();
                    waitCause.clear();
                    return true;
                }
                if (kept && reachedLimit(*last, arm).empty()) reachRefusedLimit(*kept, last);
                else if (!room.code.empty()) reachHeadroom(*last, room);
                else reachLimit(*last);
                haltMessage = withSongsSent(haltMessage, opt.songsSentBefore + res.songsSent);
                show();
            }
            if (now() >= until)
                return end("paused", "factory.reset_wait_expired",
                           "the longest wait passed without a usage reset; run the same command to wait again; nothing was sent");
            std::this_thread::sleep_for(std::chrono::milliseconds(std::max(1, opt.resetTickMs)));
        }
    };
    do {
        sendRound();
    } while (shouldWait() && waitForReset());

    auto states = cellStates(run);
    if (!states.ok() && halt.empty()) return R(states.error());
    int open = 0, lost = 0, openByLimit = 0;
    for (const auto& s : states.ok() ? states.value() : std::vector<CellState>{})  // MG-3910: run.json may be gone after a wait
        if (s.state == "pending" || s.state == "uncertain" || s.state == "failed" || s.state == "refused" || s.state == "incomplete") {
            ++open;  // MG-4047: refused; MG-3386: incomplete
            if (s.notSentAgain) ++lost;
            if (s.usageLimit) ++openByLimit;  // MG-4745
        }
    if (!halt.empty()) {
        res.state = halt;
        res.code = haltCode;
        res.message = haltMessage;
        res.exitCode = halt == "paused" ? 4 : 5;
    } else if (held && !opt.rerunCell && open > 0) {
        bool pilotOpen = false;
        for (std::size_t i = 0; i < states.value().size() && static_cast<int>(i) < pilot; ++i)
            if (states.value()[i].state == "pending") pilotOpen = true;
        if (!pilotOpen) {
            res.state = "waiting_for_release";
            res.code = "factory.pilot_hold";
            res.message = "the pilot of " + std::to_string(pilot) + " cells has run; read it, then `factory release --run DIR --author NAME`";
            res.exitCode = 4;
        } else {
            res.state = "incomplete";
            res.code = "factory.uncertain";
            res.exitCode = 3;
        }
    } else if (open == 0) {
        res.state = "done";
        res.exitCode = 0;
    } else {
        res.state = "incomplete";
        res.code = "factory.uncertain";
        const int others = open - openByLimit;  // MG-4745: a song that a usage limit stopped is counted apart
        if (others > 0) res.message = std::to_string(others) + " cells are pending, uncertain, refused, failed or incomplete";
        if (lost < others) res.message += "; rerun them only with `factory rerun`";
        if (lost > 0)  // MG-4833
            res.message += (lost < others ? ", except " + std::to_string(lost) : "; " + std::to_string(lost)) +
                           " without a record: not sent again in this plan; check the account for them, then make a new plan for those you still need";
        if (openByLimit > 0) res.message += (res.message.empty() ? "" : "; ") + limitOpenCells(openByLimit);  // MG-4745: never a rerun
        res.exitCode = 3;
    }
    if (const Status s = checkRunnerLock(run, owner); !s.ok() && s.error().code == "factory.runner_superseded") superseded = true;  // MG-5245
    if (superseded) {  // FR-002: the new owner keeps the folder's status; this runner only logs its end
        res.state = "stopped";
        res.code = "factory.runner_superseded";
        res.message = "another runner took this run folder over; this runner sent nothing more";
        res.exitCode = 5;
        appendEvent(run, now(), "runner_end", 0, 0, res.state, res.code);
        return res;
    }
    if (argvChanged)  // MG-5375: this run's songs have ended and it still holds its lock, so the list can't grow old meanwhile
        res.message += (res.message.empty() || res.message.back() == '.' ? " " : ". ") + wayOnText(songGroups(run, now(), opt.liveness, owner), pin.value()["purpose"].asString() == "study");
    // MG-5006: the message is stored first. runner_end (or the stop line) says that the person was told, so a program that ends between
    // the two tells it again at the next start.
    const auto keepStatus = [&] {
        (void)saveJson(run / "status.json", Json(JsonObject{{"state", Json(res.state)}, {"code", Json(res.code)},
                                                            {"message", Json(res.message)}, {"updated_at", Json(now())},
                                                            {"attended", Json(opt.attended)}}));
    };
    keepStatus();
    if (opt.onStep) opt.onStep("status", 0);
    if (res.state == "paused" || res.state == "stopped" || res.state == "waiting_for_release")
        appendEvent(run, now(), res.state == "waiting_for_release" ? "release_wait" : res.state == "paused" ? "pause" : "stop", 0, 0,
                    res.state, res.code);
    const bool told = appendEvent(run, now(), "runner_end", 0, 0, res.state, res.code);
    if (!told && res.state == "stopped" && batchFaultStop(res.code) && res.message.find(" comes again at every start until ") == std::string::npos) {
        res.message += stopRepeatsText("events.log");
        keepStatus();
    }
    (void)writeStatusTsv(run, true);
    (void)writeRunEnvelope(arm, opt, rt.identity(), now());  // MG-3679: facts only; changes no record and sends nothing
    return res;
}

std::filesystem::path attemptFolder(const std::filesystem::path& runDir, int cell, int attempt) { return attemptDir(runDir, cell, attempt); }

Status writeRunEnvelope(const Arm& arm, const RunOptions& opt, const Json& routeIdentity, std::int64_t now) {
    namespace env = mg::envelope;
    const fs::path& run = opt.runDir;
    auto pin = loadJson(run / "run.json");
    if (!pin) return Status::fail("factory.run", "not a factory run folder");
    auto states = cellStates(run);
    if (!states.ok()) return Status(states.error());
    const std::string purpose = (*pin)["purpose"].asString("dev");
    Json label = Json::object();
    label["dialect"] = Json(runDialect(*pin, opt));
    label["route"] = Json(arm.route);
    label["model"] = Json(arm.model);
    label["cli_version"] = Json(routeIdentity["cli_version"].asString(arm.cliVersion));
    label["effort"] = Json(arm.effort);
    // MG-4574: the planned command line of cell 1 (CliRoute::identity never filled flags_sha256)
    label["flags"] = Json(arm.route == "cli" && !(*pin)["cells"].asArray().empty() ? (*pin)["cells"].asArray().front()["argv_sha256"].asString()
                                                                                   : routeIdentity["flags_sha256"].asString());
    // MG-3654 amendment 006: a pinned sheet names its sha256 in the label (create-v1 stays the bare name).
    label["format_version"] = Json(arm.sheetSha256.empty() ? arm.sheet : arm.sheet + " sha256:" + arm.sheetSha256);
    label["judge_version"] = Json("none");
    label["brief_pool_sha256"] = (*pin)["pool_sha256"];
    JsonArray cells, outcomes;
    for (const auto& row : (*pin)["cells"].asArray())
        cells.push_back(Json(JsonObject{{"cell", Json(std::to_string(row["number"].asInt()))}, {"title", row["title"]}, {"parent_sha256", Json("")}}));
    for (const auto& s : states.value()) {
        std::string state = "pending", code = s.code;
        bool continued = false;  // MG-3912: the outcome's reason says so
        JsonArray out;
        if (s.state == "replied") {
            state = "delivered";
            const fs::path dir = attemptDir(run, s.number, s.attempt);
            if (auto raw = loadJson(dir / "record.json")) {
                const Json r = withAcceptedJoin(dir, *raw);  // MG-1373: also of a record that never ended
                continued = r["continued"].asBool(false);
                const std::string joined = r["joined"]["sha256"].asString();
                out.push_back(Json(joined.empty() ? r["reply_sha256"].asString() : joined));
            }
        } else if (s.state == "refused" || s.state == "failed") {
            state = s.state;
            if (code.empty()) code = "factory." + s.state;
        } else if (s.state == "held") {
            state = "failed";
            if (code.empty()) code = "factory.held";
        }
        if (state == "pending") code.clear();
        outcomes.push_back(Json(JsonObject{{"cell", Json(std::to_string(s.number))}, {"state", Json(state)}, {"code", Json(code)},
                                           {"reason", Json(s.state == "held" || s.state == "uncertain" ? s.state : continued ? std::string("continued") : std::string())},
                                           {"attempt", Json(s.attempt)}, {"output_sha256", Json(out)}, {"alias_of", Json("")}}));
    }
    bool anyOpen = false;
    for (const auto& o : outcomes)
        if (o["state"].asString() == "pending") anyOpen = true;
    const Json build = env::thisBuild(opt.programSha256.empty() ? std::string("unknown") : opt.programSha256);
    auto comp = completion(run);
    Json draft(JsonObject{
        {"driver", Json("factory")},
        {"treatment", Json(purpose == "conformance" ? "conformance" : "gen")},
        {"purpose", Json(purpose)},
        {"study", pin->contains("study") ? (*pin)["study"] : Json()},
        {"label", label},
        {"cells", Json(cells)},
        {"outcomes", Json(outcomes)},
        {"scope", Json(JsonObject{{"factory_arm_label", Json(arm.label)}, {"pilot", (*pin)["pilot"]}, {"pool_schema", (*pin)["pool_schema"]}})},
        {"parameters", Json(JsonObject{{"max_tokens", Json(arm.maxTokens)}, {"wall_limit_s", Json(arm.wallLimitS)},
                                       {"seeds", Json(static_cast<std::int64_t>(cells.size()))}, {"plan_sha256", Json(planSha256(*pin))}})},
        {"builds", Json(JsonObject{{"made", build}, {"scored", build}})},
        {"coverage", Json(JsonObject{{"state", Json(anyOpen ? "INCOMPLETE" : "COMPLETE")}, {"receipt_sha256", Json("")}})},
        {"verdict", Json(JsonObject{{"value", Json(comp.ok() ? completionLine(comp.value()) : std::string("completion unknown"))},
                                    {"reasons", Json::array()}})}});
    if (pin->contains("interleave")) {  // MG-3690: the envelope pins the order
        draft["parameters"]["order_seed"] = (*pin)["interleave"]["order_seed"];
        draft["parameters"]["order_sha256"] = (*pin)["interleave"]["order_sha256"];
    }
    auto done = env::completeDraft(draft, now);
    if (!done.ok()) return Status(done.error());
    return env::writeEnvelope(run, done.value());
}

}  // namespace mg::ai::factory
