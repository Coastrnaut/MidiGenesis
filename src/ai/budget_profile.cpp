// MG-1079b budget profile reader (Qt-free). See include/midigenesis/ai/budget_profile.h.
#include "midigenesis/ai/budget_profile.h"

#include <set>

#include "midigenesis/ai/authorization.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg::ai {
namespace {

Error invalid(const std::string& field, const std::string& why) { return Error{kProfileInvalidCode, field + ": " + why}; }

bool idChar(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-'; }
bool shareChar(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-'; }
bool ledgerChar(char c) { return idChar(c) || c == '.'; }
template <class F>
bool allOf(std::string_view s, F f) {
    for (char c : s)
        if (!f(c)) return false;
    return true;
}
bool hex64(std::string_view s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

// A six-decimal (or shorter) USD string, through the MG-1078 parser.
std::optional<std::int64_t> usd(const Json& v) {
    if (!v.isString()) return std::nullopt;
    return parseUsdMicros(v.asString());
}

}  // namespace

Result<BudgetProfile> parseBudgetProfile(std::string_view bytes) {
    using R = Result<BudgetProfile>;
    auto parsed = Json::parseStrict(bytes);
    if (!parsed) return R(invalid("json", parsed.error().code + " " + parsed.error().message));
    const Json& j = parsed.value();
    if (!j.isObject()) return R(invalid("json", "not a JSON object"));
    static const std::set<std::string, std::less<>> known = {"schema",      "profile_id",          "combined_cap_usd",
                                                             "shares",      "end_utc",             "opening_balance_usd",
                                                             "key_labels",  "ledger_name",         "album_bible_max_tokens"};
    for (const auto& [k, v] : j.asObject())
        if (!known.count(k)) return R(invalid("unknown field " + k, "not part of mg.budget_profile/1"));
    for (const char* k : {"schema", "profile_id", "combined_cap_usd", "shares", "end_utc", "opening_balance_usd", "key_labels",
                          "ledger_name"})
        if (!j.contains(k)) return R(invalid(k, "missing"));

    BudgetProfile p;
    if (!j["schema"].isString() || j["schema"].asString() != kBudgetProfileSchema)
        return R(invalid("schema", std::string("must be ") + kBudgetProfileSchema));

    if (!j["profile_id"].isString()) return R(invalid("profile_id", "not a string"));
    p.profileId = j["profile_id"].asString();
    if (p.profileId.empty() || p.profileId.size() > 64 || !allOf(p.profileId, idChar))
        return R(invalid("profile_id", "1..64 of [A-Za-z0-9_-]"));

    const auto combined = usd(j["combined_cap_usd"]);
    if (!combined) return R(invalid("combined_cap_usd", "a USD string with at most six fraction digits"));
    if (*combined <= 0) return R(invalid("combined_cap_usd", "must be above 0"));
    if (*combined > kCombinedCapMicros) return R(invalid("combined_cap_usd", "above the compiled combined cap of 1000 USD"));
    p.combinedCapMicros = *combined;

    const Json& shares = j["shares"];
    if (!shares.isObject()) return R(invalid("shares", "not an object"));
    if (shares.size() < 1 || shares.size() > 8) return R(invalid("shares", "1..8 shares"));
    std::int64_t sum = 0;
    for (const auto& [name, v] : shares.asObject()) {
        const std::string field = "shares." + name;
        if (name.empty() || name.size() > 32 || !allOf(name, shareChar)) return R(invalid(field, "a share name is 1..32 of [a-z0-9_-]"));
        if (!v.isObject()) return R(invalid(field, "not an object"));
        for (const auto& [k, x] : v.asObject())
            if (k != "cap_usd" && k != "owner_only") return R(invalid(field, "unknown field " + k));
        if (!v.contains("cap_usd") || !v.contains("owner_only")) return R(invalid(field, "needs cap_usd and owner_only"));
        const auto cap = usd(v["cap_usd"]);
        if (!cap || *cap <= 0) return R(invalid(field, "cap_usd must be a USD string above 0"));
        if (!v["owner_only"].isBool()) return R(invalid(field, "owner_only must be true or false"));
        sum += *cap;
        p.shares[name] = ProfileShare{*cap, v["owner_only"].asBool()};
    }
    if (sum > p.combinedCapMicros) return R(invalid("shares", "the share caps sum above combined_cap_usd"));

    if (!j["end_utc"].isString()) return R(invalid("end_utc", "not a string"));
    p.endUtc = j["end_utc"].asString();
    const auto end = parseUtcTimestamp(p.endUtc);
    if (!end) return R(invalid("end_utc", "must be YYYY-MM-DDTHH:MM:SS[.mmm]Z"));
    p.endMillis = *end;

    const auto opening = usd(j["opening_balance_usd"]);
    if (!opening) return R(invalid("opening_balance_usd", "a USD string >= 0 with at most six fraction digits"));
    p.openingBalanceMicros = *opening;

    const Json& labels = j["key_labels"];
    if (!labels.isArray()) return R(invalid("key_labels", "not an array"));
    if (labels.size() < 1 || labels.size() > kMaxRingKeys) return R(invalid("key_labels", "1..5 labels"));
    std::set<std::string> seen;
    for (const Json& l : labels.asArray()) {
        if (!l.isString()) return R(invalid("key_labels", "a label is a string"));
        const std::string s = l.asString();
        if (auto st = validateKeyLabel(s); !st.ok()) return R(invalid("key_labels", st.error().message));
        if (!seen.insert(s).second) return R(invalid("key_labels", "duplicate label"));
        p.keyLabels.push_back(s);
    }

    if (!j["ledger_name"].isString()) return R(invalid("ledger_name", "not a string"));
    p.ledgerName = j["ledger_name"].asString();
    if (p.ledgerName.empty() || p.ledgerName.size() > 64 || !allOf(p.ledgerName, ledgerChar) || p.ledgerName == "." ||
        p.ledgerName == "..")
        return R(invalid("ledger_name", "a file name of 1..64 of [A-Za-z0-9._-], not . or .."));

    if (j.contains("album_bible_max_tokens")) {
        const Json& a = j["album_bible_max_tokens"];
        if (!a.isInt() || a.asInt() < 1024 || a.asInt() > 32000) return R(invalid("album_bible_max_tokens", "an integer 1024..32000"));
        p.albumBibleMaxTokens = a.asInt();
    }
    p.sha256 = sha256Hex(std::string(bytes));
    return p;
}

Result<std::vector<ShareOpening>> parseShareOpenings(std::string_view ledgerBytes) {
    using R = Result<std::vector<ShareOpening>>;
    std::vector<ShareOpening> out;
    std::size_t start = 0;
    int lineNo = 0;
    while (start <= ledgerBytes.size()) {
        const std::size_t nl = ledgerBytes.find('\n', start);
        std::string_view line = ledgerBytes.substr(start, nl == std::string_view::npos ? std::string_view::npos : nl - start);
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        const auto bad = [&](const std::string& why) { return R(invalid("ledger", "line " + std::to_string(lineNo) + ": " + why)); };
        if (!line.empty()) {
            auto parsed = Json::parseStrict(line);
            if (!parsed || !parsed.value().isObject()) return bad("not one JSON object");
            const Json& o = parsed.value();
            for (const auto& [k, v] : o.asObject()) {
                if (k != "schema" && k != "share" && k != "profile_sha256" && k != "owner_quote" && k != "quoted_utc" && k != "recorded_utc")
                    return bad("unknown field " + k);
                if (!v.isString()) return bad(k + " is not a string");
            }
            for (const char* k : {"schema", "share", "profile_sha256", "owner_quote", "quoted_utc", "recorded_utc"})
                if (!o.contains(k)) return bad(std::string("missing ") + k);
            if (o["schema"].asString() != kShareOpeningSchema) return bad(std::string("schema must be ") + kShareOpeningSchema);
            ShareOpening s;
            s.share = o["share"].asString();
            if (s.share.empty() || s.share.size() > 32 || !allOf(s.share, shareChar)) return bad("bad share name");
            s.profileSha256 = o["profile_sha256"].asString();
            if (!hex64(s.profileSha256)) return bad("profile_sha256 must be 64 lower-case hex digits");
            const std::string quote = o["owner_quote"].asString();
            if (quote.empty() || quote.size() > 2000) return bad("owner_quote must have 1..2000 characters");
            s.quotedUtc = o["quoted_utc"].asString();
            s.recordedUtc = o["recorded_utc"].asString();
            if (!parseUtcTimestamp(s.quotedUtc) || !parseUtcTimestamp(s.recordedUtc)) return bad("times must be YYYY-MM-DDTHH:MM:SS[.mmm]Z");
            out.push_back(std::move(s));
        }
        if (nl == std::string_view::npos) break;
        start = nl + 1;
    }
    return out;
}

Status checkShareOpen(const BudgetProfile& profile, std::string_view share, const std::vector<ShareOpening>& openings) {
    const auto it = profile.shares.find(std::string(share));
    if (it == profile.shares.end())
        return Status::fail("usage.share", "the share '" + std::string(share) + "' is not in budget profile " + profile.profileId);
    if (!it->second.ownerOnly) return okStatus();
    for (const ShareOpening& o : openings)
        if (o.share == share && o.profileSha256 == profile.sha256) return okStatus();
    return Status::fail(kOwnerOnlyShareCode, "the share '" + std::string(share) +
                                                 "' is owner-only and has no opening entry for this profile (sha256 " +
                                                 profile.sha256 + ") in its ledger; nothing was reserved or sent");
}

}  // namespace mg::ai
