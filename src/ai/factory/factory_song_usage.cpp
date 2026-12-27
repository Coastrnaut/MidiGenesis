// MG-1378: per-song reported tokens of a factory run folder (see midigenesis/ai/factory.h and
// specs/1378-mg-1378-privacy-provider-spend-ledger-system-present). Reads run.json and every attempt record; writes nothing,
// starts no program and contacts nothing. A value is shown only where an attempt reported it; missing is never 0.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/platform.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

namespace {

std::optional<Json> loadJson(const fs::path& p) {
    auto t = platform::readLimited(p, std::size_t{64} << 20);
    if (!t.ok()) return std::nullopt;
    auto j = Json::parse(t.value());
    if (!j.ok()) return std::nullopt;
    return j.value();
}

// A reported count: a whole number >= 0 stored as an integer; anything else is missing for that field.
std::optional<std::int64_t> wholeCount(const Json& usage, const char* key) {
    if (!usage.contains(key)) return std::nullopt;
    const Json& v = usage[key];
    if (!v.isInt() || v.asInt() < 0) return std::nullopt;
    return v.asInt();
}

void add(std::optional<ReportedTokens>& total, std::int64_t value) {
    if (!total) total = ReportedTokens{};
    total->sum += value;
    ++total->attempts;
}

Json tokensJson(const std::optional<ReportedTokens>& t) {
    if (!t) return Json();
    return Json(JsonObject{{"sum", Json(t->sum)}, {"attempts", Json(t->attempts)}, {"origin", Json("reported")}});
}

}  // namespace

Result<std::vector<SongTokenUsage>> songTokenUsage(const fs::path& runDir) {
    using R = Result<std::vector<SongTokenUsage>>;
    const auto pin = loadJson(runDir / "run.json");
    if (!pin || !pin->isObject() || (*pin)["schema"].asString() != kRunSchema)
        return R::fail("factory.run", "not a factory run folder (no run.json of " + std::string(kRunSchema) + ")");
    std::vector<SongTokenUsage> out;
    for (const auto& row : (*pin)["cells"].asArray()) {
        SongTokenUsage s;
        s.cell = static_cast<int>(row["number"].asInt());
        s.title = row["title"].asString();
        std::error_code none;
        while (fs::exists(attemptFolder(runDir, s.cell, s.attempts + 1), none)) ++s.attempts;
        for (int k = 1; k <= s.attempts; ++k) {
            const auto rec = loadJson(attemptFolder(runDir, s.cell, k) / "record.json");
            if (!rec || !rec->isObject()) {
                s.unreadable.push_back(k);
                continue;
            }
            const Json& usage = (*rec)["usage"];
            if (!usage.isObject() || !usage["reported"].isBool() || !usage["reported"].asBool(false)) continue;
            ++s.reported;
            if (const auto in = wholeCount(usage, "input_tokens")) add(s.inputTokens, *in);
            if (const auto outTokens = wholeCount(usage, "output_tokens")) add(s.outputTokens, *outTokens);
            if (const auto reasoning = wholeCount(usage, "reasoning_tokens")) add(s.reasoningTokens, *reasoning);
        }
        s.missing = s.attempts - s.reported;
        s.reasoningMissing = s.attempts - (s.reasoningTokens ? s.reasoningTokens->attempts : 0);
        if (s.reported > 0) {
            s.hasMean = true;
            if (s.inputTokens && s.inputTokens->attempts == s.reported) s.meanInput = s.inputTokens->sum / s.reported;
            if (s.outputTokens && s.outputTokens->attempts == s.reported) s.meanOutput = s.outputTokens->sum / s.reported;
        }
        const int inputs = s.inputTokens ? s.inputTokens->attempts : 0;
        const int outputs = s.outputTokens ? s.outputTokens->attempts : 0;
        s.complete = s.missing == 0 && inputs == s.attempts && outputs == s.attempts;
        out.push_back(std::move(s));
    }
    return out;
}

Json songTokenUsageJson(const std::vector<SongTokenUsage>& songs, const std::string& runName) {
    JsonArray rows;
    for (const auto& s : songs) {
        JsonArray unreadable;
        for (int k : s.unreadable) unreadable.push_back(Json(k));
        Json mean;
        if (s.hasMean)
            mean = Json(JsonObject{{"input_tokens", s.meanInput ? Json(*s.meanInput) : Json()},
                                   {"output_tokens", s.meanOutput ? Json(*s.meanOutput) : Json()},
                                   {"denominator", Json(s.reported)}});
        rows.push_back(Json(JsonObject{{"cell", Json(s.cell)},
                                       {"title", Json(s.title)},
                                       {"attempts", Json(s.attempts)},
                                       {"reported", Json(s.reported)},
                                       {"missing", Json(s.missing)},
                                       {"input_tokens", tokensJson(s.inputTokens)},
                                       {"output_tokens", tokensJson(s.outputTokens)},
                                       {"reasoning_tokens", tokensJson(s.reasoningTokens)},
                                       {"reasoning_missing", Json(s.reasoningMissing)},
                                       {"mean_per_reported_attempt", mean},
                                       {"complete", Json(s.complete)},
                                       {"unreadable", Json(std::move(unreadable))}}));
    }
    return Json(JsonObject{{"schema", Json(kSongUsageSchema)}, {"run", Json(runName)}, {"songs", Json(std::move(rows))}});
}

std::string songTokenUsageLine(const SongTokenUsage& s) {
    const auto figure = [](const std::optional<ReportedTokens>& t) { return t ? std::to_string(t->sum) : std::string("-"); };
    return "cell " + std::to_string(s.cell) + " attempts " + std::to_string(s.attempts) + " reported " + std::to_string(s.reported) +
           " missing " + std::to_string(s.missing) + " input " + figure(s.inputTokens) + " output " + figure(s.outputTokens) +
           " reasoning " + figure(s.reasoningTokens) + " (" + std::to_string(s.reasoningTokens ? s.reasoningTokens->attempts : 0) +
           " of " + std::to_string(s.attempts) + ") " + (s.complete ? "complete" : "incomplete");
}

}  // namespace mg::ai::factory
