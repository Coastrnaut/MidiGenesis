// MG-199 tool-call quotas (see header): token buckets in integer microtokens, refilled from elapsed monotonic time.
#include "midigenesis/mcp/quotas.h"

#include <algorithm>
#include <vector>

#include "tools/tool_support.h"

namespace mg::mcp {

namespace {

constexpr std::int64_t kMicro = 1000000;

std::int64_t elapsedUs(QuotaTracker::TimePoint from, QuotaTracker::TimePoint to) {
    if (to <= from) return 0;
    return std::chrono::duration_cast<std::chrono::microseconds>(to - from).count();
}

}  // namespace

Json QuotaPolicy::toJson() const {
    Json j = Json::object();
    j["enabled"] = Json(enabled);
    j["max_argument_bytes"] = Json(static_cast<std::int64_t>(maxArgumentBytes));
    j["server_per_minute"] = Json(static_cast<std::int64_t>(serverPerMinute));
    j["server_burst"] = Json(static_cast<std::int64_t>(serverBurst));
    j["session_per_minute"] = Json(static_cast<std::int64_t>(sessionPerMinute));
    j["session_burst"] = Json(static_cast<std::int64_t>(sessionBurst));
    j["session_total"] = Json(static_cast<std::int64_t>(sessionTotal));
    return j;
}

QuotaTracker::QuotaTracker(QuotaPolicy policy) : policy_(policy) {}

std::int64_t QuotaTracker::level(const Bucket& b, std::uint32_t perMinute, std::uint32_t burst, TimePoint now) {
    const std::int64_t cap = static_cast<std::int64_t>(burst) * kMicro;
    if (!b.started) return cap;
    // micro tokens gained = elapsed_us * perMinute / 60 (perMinute tokens per 60e6 us)
    const std::int64_t us = std::min<std::int64_t>(elapsedUs(b.last, now), 3600LL * kMicro);  // an hour refills any bucket
    const std::int64_t gained = (us * static_cast<std::int64_t>(perMinute)) / 60;
    return std::min(cap, b.micro + gained);
}

std::int64_t QuotaTracker::retryMs(std::int64_t micro, std::uint32_t perMinute) {
    if (perMinute == 0) return 60000;
    const std::int64_t deficit = kMicro - micro;                                        // micro tokens missing
    const std::int64_t us = (deficit * 60 + perMinute - 1) / static_cast<std::int64_t>(perMinute);  // microseconds to refill
    return std::max<std::int64_t>(1, (us + 999) / 1000);
}

QuotaDecision QuotaTracker::admit(std::size_t argumentBytes, const std::string* sessionId, TimePoint now,
                                  const std::function<bool(const std::string&)>& sessionExists) {
    QuotaDecision d;
    if (argumentBytes > policy_.maxArgumentBytes) {
        d.allowed = false;
        d.code = "mcp.quota.arguments_too_large";
        d.message = d.code + ": arguments are " + std::to_string(argumentBytes) + " bytes; the limit is " +
                    std::to_string(policy_.maxArgumentBytes) + ". Nothing was run.";
        return d;
    }
    if (!policy_.enabled) return d;
    if (sessionExists)
        for (auto it = sessions_.begin(); it != sessions_.end();) it = sessionExists(it->first) ? std::next(it) : sessions_.erase(it);

    const std::int64_t serverLevel = level(server_, policy_.serverPerMinute, policy_.serverBurst, now);
    SessionState* st = nullptr;
    std::int64_t sessionLevel = 0;
    if (sessionId) {
        st = &sessions_[*sessionId];
        if (st->calls >= policy_.sessionTotal) {
            d.allowed = false;
            d.code = "mcp.quota.session_exhausted";
            d.message = d.code + ": this session used its " + std::to_string(policy_.sessionTotal) +
                        " tool calls; close it and open a new session. Nothing was run.";
            return d;
        }
        sessionLevel = level(st->bucket, policy_.sessionPerMinute, policy_.sessionBurst, now);
        if (sessionLevel < kMicro) {
            d.allowed = false;
            d.code = "mcp.quota.rate_limited";
            d.retryAfterMs = retryMs(sessionLevel, policy_.sessionPerMinute);
            d.message = d.code + ": too many tool calls for this session (burst " + std::to_string(policy_.sessionBurst) + ", " +
                        std::to_string(policy_.sessionPerMinute) + " per minute); retry after " + std::to_string(d.retryAfterMs) +
                        " ms. Nothing was run.";
            return d;
        }
    }
    if (serverLevel < kMicro) {
        d.allowed = false;
        d.code = "mcp.quota.rate_limited";
        d.retryAfterMs = retryMs(serverLevel, policy_.serverPerMinute);
        d.message = d.code + ": too many tool calls for this server (burst " + std::to_string(policy_.serverBurst) + ", " +
                    std::to_string(policy_.serverPerMinute) + " per minute); retry after " + std::to_string(d.retryAfterMs) +
                    " ms. Nothing was run.";
        return d;
    }
    server_.micro = serverLevel - kMicro;
    server_.last = now;
    server_.started = true;
    if (st) {
        st->bucket.micro = sessionLevel - kMicro;
        st->bucket.last = now;
        st->bucket.started = true;
        ++st->calls;
    }
    return d;
}

QuotaTracker::SessionView QuotaTracker::session(const std::string& sessionId, TimePoint now) const {
    SessionView v;
    auto it = sessions_.find(sessionId);
    const Bucket empty;
    const Bucket& b = it == sessions_.end() ? empty : it->second.bucket;
    v.callsUsed = it == sessions_.end() ? 0 : it->second.calls;
    v.callsRemaining = policy_.sessionTotal > v.callsUsed ? policy_.sessionTotal - v.callsUsed : 0;
    v.tokensAvailable = static_cast<std::uint32_t>(level(b, policy_.sessionPerMinute, policy_.sessionBurst, now) / kMicro);
    return v;
}

std::uint32_t QuotaTracker::serverTokens(TimePoint now) const {
    return static_cast<std::uint32_t>(level(server_, policy_.serverPerMinute, policy_.serverBurst, now) / kMicro);
}

void registerQuotaTools(ToolRegistry& r) {
    using namespace support;
    Json in = objectSchema({{"session_id", parse(kSessionIdSchema)}}, {});
    Json out = parse(R"({"type":"object","required":["policy","server_tokens_available"],"properties":{
        "policy":{"type":"object","required":["enabled","max_argument_bytes","server_per_minute","server_burst","session_per_minute","session_burst","session_total"],
          "properties":{"enabled":{"type":"boolean"},"max_argument_bytes":{"type":"integer","minimum":0},"server_per_minute":{"type":"integer","minimum":0},
          "server_burst":{"type":"integer","minimum":0},"session_per_minute":{"type":"integer","minimum":0},"session_burst":{"type":"integer","minimum":0},
          "session_total":{"type":"integer","minimum":0}}},
        "server_tokens_available":{"type":"integer","minimum":0},
        "session":{"type":"object","required":["calls_used","calls_remaining","tokens_available"],"properties":{
          "calls_used":{"type":"integer","minimum":0},"calls_remaining":{"type":"integer","minimum":0},"tokens_available":{"type":"integer","minimum":0}}}}})");
    addTool(r, "workspace.quota", "Show tool-call quotas",
            "Reports the server's tool-call limits (argument size, calls per minute and burst for the server and for each session, "
            "calls per session) and, for a session, the calls used, calls remaining and calls available right now. Calls beyond "
            "these limits are refused with mcp.quota.* errors and run nothing.",
            std::move(in), std::move(out), {"workspace.session"}, SideEffect::ReadOnly, [](const Json& args, ToolContext& ctx) {
                if (!ctx.quotas) return fail("mcp.quota.unavailable", "quotas are not tracked by this host");
                const auto now = ctx.now;
                Json o = Json::object();
                o["policy"] = ctx.quotas->policy().toJson();
                o["server_tokens_available"] = Json(static_cast<std::int64_t>(ctx.quotas->serverTokens(now)));
                const std::string sid = args["session_id"].asString("");
                if (!sid.empty()) {
                    if (!ctx.workspace || !ctx.workspace->session(sid)) return fail("mcp.workspace.unknown_session", "unknown or closed session");
                    const auto v = ctx.quotas->session(sid, now);
                    Json s = Json::object();
                    s["calls_used"] = Json(static_cast<std::int64_t>(v.callsUsed));
                    s["calls_remaining"] = Json(static_cast<std::int64_t>(v.callsRemaining));
                    s["tokens_available"] = Json(static_cast<std::int64_t>(v.tokensAvailable));
                    o["session"] = std::move(s);
                }
                return ok(std::move(o));
            });
}

}  // namespace mg::mcp
