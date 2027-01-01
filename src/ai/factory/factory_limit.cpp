// MG-4745: what the factory says about a song that a usage limit stopped, and which older records were stopped by one.
// Contract: specs/4745-mg-4745-usage-limit-named-wait/contracts/limit-advice.md. Qt-free; reads the run folder, never writes.
#include <algorithm>
#include <cctype>
#include <ctime>

#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

std::string capital(std::string s) {
    if (!s.empty()) s.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(s.front())));
    return s;
}

// The codes under which older programs recorded a song that a usage limit had stopped.
bool olderLimitCode(const std::string& code) {
    return code == "cli.model_swap" || code == "cli.error_result" || code == "factory.cli_continued" || code == "cli.uncertain" || code == "cli.network";
}

// The files that hold the texts of the answers; stream.jsonl when no other file does.
std::vector<std::string> textFiles(const fs::path& dir, const StreamFacts& facts) {
    std::vector<std::string> files;
    bool text = false;
    for (std::size_t i = 0; i < facts.replies.size(); ++i) {
        if (facts.replies[i].text.empty()) continue;
        text = true;
        const std::string name = "reply-" + std::to_string(i + 1) + ".txt";
        if (fs::exists(dir / name)) files.push_back(name);
    }
    if (text && files.empty()) files.push_back(fs::exists(dir / "reply.txt") ? "reply.txt" : "stream.jsonl");
    return files;
}

}  // namespace

std::string estTime(std::int64_t t) {
    const std::tm tm = platform::utcCalendar(static_cast<std::time_t>(t - 5 * 3600));
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M EST", &tm);
    return buf;
}

bool usageLimitCode(const std::string& code) {
    return code == "cli.session_limit" || code == "cli.weekly_limit" || code == "cli.model_limit" || code == "cli.credit_limit" || code == "cli.usage_limit";
}

CliLimit limitOfCode(const std::string& code) {
    CliLimit l;
    if (!usageLimitCode(code)) return l;
    l.kind = code == "cli.usage_limit" ? std::string("unknown") : code.substr(4, code.size() - 4 - std::string("_limit").size());
    return l;
}

std::string limitAdvice(const UsageLimit& u, bool othersWait, std::int64_t now) {
    const CliLimit& l = u.limit;
    const std::string name = cliLimitName(l);
    std::string s;
    if (l.kind == "credit") {  // no reset need come: waiting alone may not help
        s = "A spend or credit limit was reached. Add credit or change the limit in your account; waiting alone may not help.";
        if (l.resetsAt > now) s += " It is due to reset on " + estTime(l.resetsAt) + ".";
    } else if (l.resetsAt > now) {
        s = "Wait until " + estTime(l.resetsAt) + ". " + capital(name) + " resets then.";
    } else if (l.resetsAt > 0) {
        s = capital(name) + " was due to reset on " + estTime(l.resetsAt) + ".";
    } else {
        s = "Wait until " + name + " resets" + (l.resetText.empty() ? std::string() : " (Claude Code wrote: resets " + l.resetText + ")") +
            ". Your account page shows when.";
    }
    if (l.kind == "model") s += " Runs of other models can go on.";
    if (!u.files.empty()) {
        std::string names;
        for (const auto& f : u.files) names += (names.empty() ? "" : ", ") + f;
        s += " Text came before the limit: " + names + ". It is incomplete. Sending this song again is a new request and uses allowance again.";
    } else if (u.answers == 0) {
        s += " Claude refused the request before it answered.";
    } else if (u.answers > 0) {
        s += u.answers == 1 ? std::string(" One answer came before the limit, without song text. It used allowance.")
                            : " " + std::to_string(u.answers) + " answers came before the limit, without song text. They used allowance.";
        s += " Sending this song again uses allowance again.";
    }  // not known: nothing is said about it
    if (othersWait) s += " Songs that were not sent yet go on with factory run after that.";
    return s;
}

std::string limitOpenCells(int count) {
    return std::to_string(count) + (count == 1 ? " cell was stopped by a usage limit and stays open" : " cells were stopped by a usage limit and stay open") +
           "; `factory status` shows what to do";
}

std::optional<UsageLimit> usageLimitOf(const fs::path& attemptDir, const Json& record, const Json& arm) {
    const std::string code = record["code"].asString(), state = record["state"].asString();
    UsageLimit u;
    const bool named = usageLimitCode(code);
    if (named) {
        u.limit = cliLimitFromJson(record["limit"]);
        if (u.limit.kind.empty()) u.limit = limitOfCode(code);
        if (record["limit_text"]["files"].isArray())
            for (const auto& f : record["limit_text"]["files"].asArray()) u.files.push_back(f.asString());
        if (record["limit_answers"].isInt()) {
            u.answers = static_cast<int>(record["limit_answers"].asInt());
            return u;
        }
        if (arm["route"].asString() != "cli") return u;
    } else if (!olderLimitCode(code) || state == "replied" || state == "delivered") {
        return std::nullopt;
    }
    const auto stream = platform::readLimited(attemptDir / "stream.jsonl", kCliMaxStreamBytes);
    if (!stream.ok() || stream.value().empty()) return named ? std::optional<UsageLimit>(u) : std::nullopt;
    if (!named) {  // today's rule decides, so a second model, a void song or an answer after the limit's sign gives no limit
        CliExpectations expect;
        const std::string alias = arm["model_alias"].asString();
        if (alias.empty()) expect.model = arm["model"].asString();
        else expect.modelAlias = alias;
        const CliStreamRecord read = parseCliStream(stream.value(), expect, false);
        if (!usageLimitCode(read.response.failure.code)) return std::nullopt;
        u.limit = read.limit;
        u.recordedAs = code;
    }
    const StreamFacts facts = streamFacts(stream.value());
    u.answers = static_cast<int>(facts.replies.size());
    if (u.files.empty()) u.files = textFiles(attemptDir, facts);
    return u;
}

bool limitNeedsYes(const CellState& s) { return s.attempt > 0 && s.usageLimit && s.usageLimit->answers != 0; }

bool endNotKnown(const CellState& s) {
    return s.attempt > 0 && (s.state == "uncertain" || (s.state == "failed" && !s.usageLimit && (cliEndUnknown(s.code) || s.code == "cli.malformed")));
}

std::string paidPartMessage(const UsageLimit& u, int cell, const std::string& folder) {
    std::string s = "cell " + std::to_string(cell) + " was stopped by " + cliLimitName(u.limit);
    if (u.answers < 0)
        return s + ", and it can't be read whether an answer had come before. A part of this song may already have been paid for (or counted against "
                   "your allowance). Nothing was sent now. Check the account first.";
    const bool one = u.answers == 1;
    s += " after " + std::to_string(u.answers) + (one ? " answer had come. That answer is" : " answers had come. Those answers are") +
         " already paid for (or counted against your allowance).";
    if (!u.files.empty()) {
        std::string names;
        for (const auto& f : u.files) names += (names.empty() ? "" : ", ") + f;
        s += std::string(one ? " Its" : " Their") + " text is incomplete: " + names + " in " + folder + ".";
    }
    return s + " Nothing was sent now.";
}

std::string usageLimitNote(const UsageLimit& u, int cell) {
    if (u.recordedAs.empty()) return "";
    return "cell " + std::to_string(cell) + " was stopped by " + cliLimitName(u.limit) + " (recorded as " + u.recordedAs + ")";
}

}  // namespace mg::ai::factory
