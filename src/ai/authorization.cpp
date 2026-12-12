// MG-1078: `mg.auth/1` authorization record parser and checker (Qt-free). See include/midigenesis/ai/authorization.h.
#include "midigenesis/ai/authorization.h"

#include <algorithm>
#include <array>
#include <set>

#include "midigenesis/core/json.h"

namespace mg::ai {
namespace {

constexpr std::array<const char*, 12> kFields = {"schema",        "authorization_id", "mode",          "provider",
                                                 "model",         "share",            "cap_usd",       "commands",
                                                 "not_before_utc", "not_after_utc",   "approved_by",   "approval_quote"};
constexpr const char* kApprovedUtc = "approved_utc";

Result<AuthorizationRecord> bad(const std::string& code, const std::string& field, const std::string& what) {
    return Result<AuthorizationRecord>::fail(code, field + ": " + what);
}

std::size_t codePoints(std::string_view s) {
    std::size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

bool idForm(std::string_view s) {
    if (s.empty() || s.size() > 64) return false;
    return std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

bool printableAscii(std::string_view s, std::size_t maxLen) {
    if (s.empty() || s.size() > maxLen) return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return c >= 0x20 && c <= 0x7E; });
}

bool commandForm(std::string_view s) {
    if (s.empty() || s.size() > 32) return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'a' && c <= 'z') || c == '-'; });
}

std::int64_t daysFromCivil(std::int64_t y, unsigned m, unsigned d) {
    y -= m <= 2;
    const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

}  // namespace

std::optional<std::int64_t> parseUtcTimestamp(std::string_view t) {
    // YYYY-MM-DDTHH:MM:SSZ or YYYY-MM-DDTHH:MM:SS.mmmZ
    if (t.size() != 20 && t.size() != 24) return std::nullopt;
    auto digits = [&](std::size_t pos, std::size_t n, int& out) {
        out = 0;
        for (std::size_t i = pos; i < pos + n; ++i) {
            if (t[i] < '0' || t[i] > '9') return false;
            out = out * 10 + (t[i] - '0');
        }
        return true;
    };
    int y, mo, d, h, mi, s, ms = 0;
    if (!digits(0, 4, y) || t[4] != '-' || !digits(5, 2, mo) || t[7] != '-' || !digits(8, 2, d) || t[10] != 'T' ||
        !digits(11, 2, h) || t[13] != ':' || !digits(14, 2, mi) || t[16] != ':' || !digits(17, 2, s))
        return std::nullopt;
    if (t.size() == 24) {
        if (t[19] != '.' || !digits(20, 3, ms) || t[23] != 'Z') return std::nullopt;
    } else if (t[19] != 'Z') {
        return std::nullopt;
    }
    static constexpr int kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    if (mo < 1 || mo > 12 || d < 1 || d > kDays[mo - 1] + (mo == 2 && leap ? 1 : 0) || h > 23 || mi > 59 || s > 59) return std::nullopt;
    const std::int64_t days = daysFromCivil(y, static_cast<unsigned>(mo), static_cast<unsigned>(d));
    return ((days * 24 + h) * 60 + mi) * 60000 + std::int64_t(s) * 1000 + ms;
}

std::optional<std::int64_t> parseUsdMicros(std::string_view t) {
    if (t.empty() || t.size() > 24) return std::nullopt;
    const auto dot = t.find('.');
    const std::string_view whole = t.substr(0, dot);
    const std::string_view frac = dot == std::string_view::npos ? std::string_view{} : t.substr(dot + 1);
    if (whole.empty() || whole.size() > 12 || (dot != std::string_view::npos && (frac.empty() || frac.size() > 6))) return std::nullopt;
    if (whole.size() > 1 && whole[0] == '0') return std::nullopt;
    std::int64_t v = 0;
    for (char c : whole) {
        if (c < '0' || c > '9') return std::nullopt;
        v = v * 10 + (c - '0');
    }
    std::int64_t f = 0;
    std::size_t n = 0;
    for (char c : frac) {
        if (c < '0' || c > '9') return std::nullopt;
        f = f * 10 + (c - '0');
        ++n;
    }
    for (; n < 6; ++n) f *= 10;
    return v * 1000000 + f;
}

Result<AuthorizationRecord> parseAuthorization(std::string_view bytes) {
    if (bytes.size() > kAuthMaxBytes) return bad("auth.malformed", "record", "larger than 64 KiB");
    auto parsed = Json::parseStrict(bytes);
    if (!parsed) return bad("auth.malformed", "record", parsed.error().code);
    const Json& j = parsed.value();
    if (!j.isObject()) return bad("auth.malformed", "record", "not a JSON object");
    const JsonObject& o = j.asObject();

    AuthorizationRecord r;
    auto str = [&](const char* k, std::string& out) -> std::optional<Result<AuthorizationRecord>> {
        auto it = o.find(k);
        if (it == o.end()) return std::nullopt;
        if (!it->second.isString()) return bad("auth.malformed", k, "not a string");
        out = it->second.asString();
        return std::nullopt;
    };
    std::string schema, cap, nb, na, ap;
    for (auto [k, out] : std::initializer_list<std::pair<const char*, std::string*>>{
             {"schema", &schema}, {"authorization_id", &r.authorizationId}, {"mode", &r.mode}, {"provider", &r.provider},
             {"model", &r.model}, {"share", &r.share}, {"cap_usd", &cap}, {"not_before_utc", &nb}, {"not_after_utc", &na},
             {"approved_by", &r.approvedBy}, {"approval_quote", &r.approvalQuote}, {kApprovedUtc, &ap}})
        if (auto e = str(k, *out)) return *e;

    // Forms of the fields that are present (auth.malformed comes before unknown and missing fields).
    if (o.contains("schema") && schema != kAuthSchema) return bad("auth.malformed", "schema", "not mg.auth/1");
    if (o.contains("authorization_id") && !idForm(r.authorizationId)) return bad("auth.malformed", "authorization_id", "1..64 of [A-Za-z0-9_-]");
    // MG-1215: mode subscription = a Claude Code CLI experiment run (provider claude-cli, share none, cap 0; owner Q2/Q3).
    if (o.contains("mode") && r.mode != "paid" && r.mode != "local_model" && r.mode != "subscription")
        return bad("auth.malformed", "mode", "paid, local_model or subscription");
    const bool paid = r.mode == "paid";
    const bool subscription = r.mode == "subscription";
    if (o.contains("provider") && o.contains("mode") && r.provider != (paid ? "claude" : subscription ? "claude-cli" : "local"))
        return bad("auth.malformed", "provider",
                   paid ? "claude for mode paid" : subscription ? "claude-cli for mode subscription" : "local for mode local_model");
    if (o.contains("model") && !printableAscii(r.model, 128)) return bad("auth.malformed", "model", "1..128 printable ASCII");
    if (o.contains("share") && o.contains("mode") &&
        !(paid ? (r.share == "research" || r.share == "engineering") : r.share == "none"))
        return bad("auth.malformed", "share", paid ? "research or engineering for mode paid" : "none for mode local_model or subscription");
    if (o.contains("cap_usd")) {
        const auto micros = parseUsdMicros(cap);
        if (!micros) return bad("auth.malformed", "cap_usd", "decimal with at most 6 fraction digits");
        if (o.contains("mode") && (paid ? *micros <= 0 : *micros != 0))
            return bad("auth.malformed", "cap_usd", paid ? "above 0 for mode paid" : "0 for mode local_model or subscription");
        r.capMicros = *micros;
    }
    if (auto it = o.find("commands"); it != o.end()) {
        if (!it->second.isArray() || it->second.asArray().empty()) return bad("auth.malformed", "commands", "non-empty array");
        std::set<std::string> seen;
        for (const Json& c : it->second.asArray()) {
            if (!c.isString() || !commandForm(c.asString())) return bad("auth.malformed", "commands", "command names");
            if (!seen.insert(c.asString()).second) return bad("auth.malformed", "commands", "duplicate command");
            r.commands.push_back(c.asString());
        }
    }
    struct Ts { const char* key; const std::string* text; std::int64_t* out; };
    for (const Ts& t : {Ts{"not_before_utc", &nb, &r.notBeforeMs}, Ts{"not_after_utc", &na, &r.notAfterMs}, Ts{kApprovedUtc, &ap, &r.approvedMs}}) {
        if (!o.contains(t.key)) continue;
        const auto ms = parseUtcTimestamp(*t.text);
        if (!ms) return bad("auth.malformed", t.key, "YYYY-MM-DDTHH:MM:SS[.mmm]Z");
        *t.out = *ms;
    }
    if (o.contains("not_before_utc") && o.contains("not_after_utc") && r.notBeforeMs >= r.notAfterMs)
        return bad("auth.malformed", "not_after_utc", "not after not_before_utc");
    if (o.contains("approved_by") && (r.approvedBy.empty() || codePoints(r.approvedBy) > 64)) return bad("auth.malformed", "approved_by", "1..64 characters");
    if (o.contains("approval_quote") && (r.approvalQuote.empty() || codePoints(r.approvalQuote) > 2000))
        return bad("auth.malformed", "approval_quote", "1..2000 characters");

    for (const auto& [k, v] : o) {
        const bool known = k == kApprovedUtc || std::any_of(kFields.begin(), kFields.end(), [&](const char* f) { return k == f; });
        if (!known) return bad("auth.unknown_field", k, "not a field of mg.auth/1");
    }
    for (const char* f : kFields)
        if (!o.contains(f)) return bad("auth.missing_field", f, "required");
    if (!o.contains(kApprovedUtc)) return bad("auth.missing_field", kApprovedUtc, "required");
    return r;
}

AuthorizationVerdict checkAuthorization(const AuthorizationRecord& r, const AuthorizationRequest& q, std::optional<std::int64_t> now,
                                        std::int64_t shareCapMicros) {
    AuthorizationVerdict v;
    auto refuse = [&](std::string code, std::string field, std::string message) {
        v.ok = false;
        v.code = std::move(code);
        v.field = std::move(field);
        v.message = std::move(message);
        return v;
    };
    if (!now) return refuse("auth.clock_unavailable", "", "the UTC clock could not be read");
    if (r.mode != q.mode) return refuse("auth.mismatch", "mode", "the record is for mode " + r.mode);
    if (r.provider != q.provider) return refuse("auth.mismatch", "provider", "the record is for provider " + r.provider);
    if (r.model != q.model) return refuse("auth.mismatch", "model", "the record is for another model");
    if (r.share != q.share) return refuse("auth.mismatch", "share", "the record is for share " + r.share);
    if (std::find(r.commands.begin(), r.commands.end(), q.command) == r.commands.end())
        return refuse("auth.mismatch", "command", "the record does not cover command " + q.command);
    if (*now < r.notBeforeMs) return refuse("auth.not_yet_valid", "not_before_utc", "the record is not valid yet");
    if (*now >= r.notAfterMs) return refuse("auth.expired", "not_after_utc", "the record has expired");
    if (r.capMicros > shareCapMicros) return refuse("auth.over_share", "cap_usd", "the record's cap is above the share");
    v.ok = true;
    return v;
}

}  // namespace mg::ai
