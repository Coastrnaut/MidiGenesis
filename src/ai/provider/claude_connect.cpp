// MG-587 one-step Claude connect: pure decision logic (see the header). No Qt, no network, no I/O.
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/secret_scan.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace mg::ai {

namespace {

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v'; }

std::string_view trim(std::string_view s) {
    while (!s.empty() && isSpace(s.front())) s.remove_prefix(1);
    while (!s.empty() && isSpace(s.back())) s.remove_suffix(1);
    return s;
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string clip(std::string s, std::size_t n) {
    if (s.size() > n) s.resize(n);
    return s;
}

bool hasControl(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7f; });
}

// Days since 1970-01-01 for a proleptic Gregorian date (Howard Hinnant's days_from_civil).
std::int64_t daysFromCivil(std::int64_t y, unsigned m, unsigned d) {
    y -= m <= 2 ? 1 : 0;
    const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? static_cast<unsigned>(-3) : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

bool digits(std::string_view s, std::size_t pos, std::size_t n, int& out) {
    if (pos + n > s.size()) return false;
    int v = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const char c = s[pos + i];
        if (c < '0' || c > '9') return false;
        v = v * 10 + (c - '0');
    }
    out = v;
    return true;
}

int lineRank(ModelLine l) {
    switch (l) {
        case ModelLine::Opus: return 0;
        case ModelLine::Sonnet: return 1;
        case ModelLine::Haiku: return 2;
        default: return 3;
    }
}

int lifecycleRank(const std::string& lifecycle) { return lifecycle == "deprecated" ? 1 : 0; }

// true when a should be preferred over b (same line class): active first, newest release, then the provider's order.
bool newer(const ListedClaudeModel& a, const ListedClaudeModel& b) {
    if (lifecycleRank(a.lifecycle) != lifecycleRank(b.lifecycle)) return lifecycleRank(a.lifecycle) < lifecycleRank(b.lifecycle);
    if (a.createdEpoch != b.createdEpoch) return a.createdEpoch > b.createdEpoch;
    return a.listIndex < b.listIndex;
}

std::string redacted(std::string text, std::string_view key) { return redactKey(std::move(text), key); }

}  // namespace

namespace {
bool startsWithNoCase(std::string_view s, std::string_view prefix) {
    if (s.size() < prefix.size()) return false;
    for (std::size_t i = 0; i < prefix.size(); ++i) {
        char a = s[i], b = prefix[i];
        if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = static_cast<char>(b - 'A' + 'a');
        if (a != b) return false;
    }
    return true;
}
}  // namespace

KeyShapeIssue keyShapeIssue(std::string_view key) {
    const auto k = trim(key);
    if (k.empty()) return KeyShapeIssue::Empty;
    // A web address first: a console URL is refused as an address whatever its length.
    if (k.find("://") != std::string_view::npos) return KeyShapeIssue::Url;
    for (std::string_view host : {"www.", "anthropic.com", "console.anthropic.com", "api.anthropic.com", "claude.com", "platform.claude.com", "claude.ai"})
        if (startsWithNoCase(k, host)) return KeyShapeIssue::Url;
    for (std::string_view prefix : {"sk-proj-", "sk-svcacct-", "sk-or-", "AIza", "gsk_", "xai-", "hf_", "pplx-"})
        if (k.substr(0, prefix.size()) == prefix) return KeyShapeIssue::WrongProvider;
    if (k.size() < kMinClaudeKeyLength) return KeyShapeIssue::TooShort;
    if (k.size() > kMaxClaudeKeyLength) return KeyShapeIssue::TooLong;
    for (char c : k)
        if (static_cast<unsigned char>(c) <= 0x20 || static_cast<unsigned char>(c) >= 0x7f) return KeyShapeIssue::BadCharacters;
    return KeyShapeIssue::None;
}

std::string keyShapeIssueName(KeyShapeIssue i) {
    switch (i) {
        case KeyShapeIssue::None: return "none";
        case KeyShapeIssue::Empty: return "empty";
        case KeyShapeIssue::TooShort: return "too_short";
        case KeyShapeIssue::TooLong: return "too_long";
        case KeyShapeIssue::BadCharacters: return "bad_characters";
        case KeyShapeIssue::WrongProvider: return "wrong_provider";
        case KeyShapeIssue::Url: return "url";
    }
    return "none";
}

Result<std::string> validateKeyShape(std::string_view key) {
    auto fail = [](const char* why) { return Result<std::string>::fail("connect.key_format", why); };
    switch (keyShapeIssue(key)) {
        case KeyShapeIssue::None: return std::string(trim(key));
        case KeyShapeIssue::Empty: return fail("Paste your Claude API key into the field first.");
        case KeyShapeIssue::TooShort: return fail("This does not look like a Claude API key: it is too short. Copy the whole key from the Claude Console.");
        case KeyShapeIssue::TooLong: return fail("This does not look like a Claude API key: it is too long.");
        case KeyShapeIssue::BadCharacters: return fail("This does not look like a Claude API key: it contains spaces or characters a key never has.");
        case KeyShapeIssue::WrongProvider: return fail("This looks like a key for another AI provider, not a Claude API key. Nothing was sent. Copy a key from the Claude Console.");
        case KeyShapeIssue::Url: return fail("This is a web address, not a key. Nothing was sent. Open the page, copy the API key itself and paste it here.");
    }
    return fail("This does not look like a Claude API key.");
}

Result<std::string> validateClaudeKey(std::string_view key) {
    using R = Result<std::string>;
    switch (keyShapeIssue(key)) {
        case KeyShapeIssue::None: return std::string(trim(key));
        case KeyShapeIssue::Empty: return R::fail("cred.empty", "the API key is empty");
        case KeyShapeIssue::TooShort: return R::fail("cred.too_short", "the API key is too short to be valid");
        case KeyShapeIssue::TooLong: return R::fail("cred.too_long", "the API key is too long to be valid");
        case KeyShapeIssue::BadCharacters: return R::fail("cred.bad_chars", "the API key contains spaces or characters that are not allowed");
        case KeyShapeIssue::WrongProvider:
            return R::fail("cred.wrong_provider", "this looks like a key for another AI provider, not a Claude API key; copy a key from the Claude Console");
        case KeyShapeIssue::Url:
            return R::fail("cred.web_address", "this is a web address, not a key; open the page, copy the API key itself and paste it here");
    }
    return R::fail("cred.bad_chars", "this does not look like a Claude API key");
}

std::string recoveryOfferName(RecoveryOffer o) {
    return o == RecoveryOffer::WorkOffline ? "work_offline" : "local_model";
}

std::vector<RecoveryOffer> connectRecoveryOffers(const ConnectError& e) {
    if (e.kind != ConnectErrorKind::StoreFailed) return {};
    return {RecoveryOffer::WorkOffline, RecoveryOffer::LocalModel};
}

std::string redactKey(std::string text, std::string_view key) {
    // MG-1031: the Connect profile of the boundary secret scanner: the trimmed key and every registered session
    // secret, then sk-ant- tokens and "bearer <token>" (case-insensitive, one space; a Unicode space is accepted).
    static_assert(std::string_view(kKeyRedactionMarker) == "[REDACTED]");
    return secretscan::maskKeys(text, secretscan::MaskProfile::Connect, {std::string(key)});
}

std::int64_t parseRfc3339(std::string_view s) {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
    if (!digits(s, 0, 4, y) || s.size() < 20 || s[4] != '-' || !digits(s, 5, 2, mo) || s[7] != '-' || !digits(s, 8, 2, d) ||
        (s[10] != 'T' && s[10] != 't' && s[10] != ' ') || !digits(s, 11, 2, h) || s[13] != ':' || !digits(s, 14, 2, mi) || s[16] != ':' ||
        !digits(s, 17, 2, se))
        return 0;
    if (mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || se > 60) return 0;
    std::size_t p = 19;
    if (p < s.size() && s[p] == '.') {
        ++p;
        const std::size_t start = p;
        while (p < s.size() && s[p] >= '0' && s[p] <= '9') ++p;
        if (p == start) return 0;
    }
    std::int64_t offset = 0;
    if (p < s.size() && (s[p] == 'Z' || s[p] == 'z')) {
        ++p;
    } else if (p < s.size() && (s[p] == '+' || s[p] == '-')) {
        int oh = 0, om = 0;
        if (!digits(s, p + 1, 2, oh) || p + 3 >= s.size() || s[p + 3] != ':' || !digits(s, p + 4, 2, om) || oh > 23 || om > 59) return 0;
        offset = (s[p] == '+' ? 1 : -1) * (static_cast<std::int64_t>(oh) * 3600 + om * 60);
        p += 6;
    } else {
        return 0;
    }
    if (p != s.size()) return 0;
    const std::int64_t t = daysFromCivil(y, static_cast<unsigned>(mo), static_cast<unsigned>(d)) * 86400 + h * 3600 + mi * 60 + se - offset;
    return t > 0 ? t : 0;
}

Result<ClaudeModelsPage> parseModelsPage(std::string_view body, int indexBase) {
    auto bad = [](const char* why) { return Result<ClaudeModelsPage>::fail("connect.malformed", why); };
    Json::Limits lim;
    lim.maxBytes = 8u * 1024u * 1024u;
    lim.maxDepth = 32;
    auto parsed = Json::parse(body, lim);
    if (!parsed.ok() || !parsed.value().isObject()) return bad("the model list is not a JSON object");
    const Json& root = parsed.value();
    if (!root["data"].isArray()) return bad("the model list has no data array");
    ClaudeModelsPage page;
    page.hasMore = root["has_more"].asBool(false);
    page.lastId = root["last_id"].isString() ? clip(root["last_id"].asString(), kMaxListedModelIdLength * 2) : std::string();
    if (page.hasMore && page.lastId.empty()) return bad("the model list says there is more but gives no cursor");
    int index = indexBase;
    for (const auto& e : root["data"].asArray()) {
        if (!e.isObject() || !e["id"].isString()) continue;
        ListedClaudeModel m;
        m.id = e["id"].asString();
        if (m.id.empty() || m.id.size() > kMaxListedModelIdLength || hasControl(m.id)) continue;
        m.displayName = e["display_name"].isString() ? clip(e["display_name"].asString(), kMaxListedModelNameLength) : std::string();
        if (m.displayName.empty() || hasControl(m.displayName)) m.displayName = m.id;
        m.createdAt = e["created_at"].isString() ? clip(e["created_at"].asString(), 64) : std::string();
        m.createdEpoch = parseRfc3339(m.createdAt);
        if (e["lifecycle"].isString()) m.lifecycle = lower(clip(e["lifecycle"].asString(), 32));
        if (e["retires_at"].isString()) {  // MG-1362: a date that cannot be read is kept as text and never guessed
            m.retiresAt = clip(e["retires_at"].asString(), 64);
            m.retiresEpoch = parseRfc3339(m.retiresAt);
        }
        m.lineKnown = e.contains("line");
        if (e["line"].isString()) m.line = lower(clip(e["line"].asString(), 32));
        if (e["max_input_tokens"].isNumber()) m.maxInputTokens = std::max<std::int64_t>(0, e["max_input_tokens"].asInt());
        if (e["max_tokens"].isNumber()) m.maxTokens = std::max<std::int64_t>(0, e["max_tokens"].asInt());
        if (e["capabilities"].isObject()) m.capabilities = e["capabilities"];
        m.listIndex = index++;
        page.models.push_back(std::move(m));
    }
    return page;
}

std::string modelsPageQuery(std::string_view afterId) {
    std::string q = "limit=" + std::to_string(kModelsPageLimit);
    if (afterId.empty()) return q;
    q += "&after_id=";
    static const char* hex = "0123456789ABCDEF";
    for (char c : afterId) {
        const auto u = static_cast<unsigned char>(c);
        if (std::isalnum(u) || c == '-' || c == '_' || c == '.' || c == '~') {
            q += c;
        } else {
            q += '%';
            q += hex[u >> 4];
            q += hex[u & 0xF];
        }
    }
    return q;
}

ModelLine modelLineOf(const ListedClaudeModel& m) {
    std::string l;
    if (m.lineKnown) {
        l = m.line;
        if (l.empty()) return ModelLine::None;  // null line: the provider says no line; never guessed from the id
    } else {
        const std::string name = lower(m.displayName);  // older responses without "line"
        if (name.find("opus") != std::string::npos) return ModelLine::Opus;
        if (name.find("sonnet") != std::string::npos) return ModelLine::Sonnet;
        if (name.find("haiku") != std::string::npos) return ModelLine::Haiku;
        return ModelLine::Other;
    }
    if (l == "opus") return ModelLine::Opus;
    if (l == "sonnet") return ModelLine::Sonnet;
    if (l == "haiku") return ModelLine::Haiku;
    return ModelLine::Other;
}

std::string modelLineName(ModelLine l) {
    switch (l) {
        case ModelLine::Opus: return "opus";
        case ModelLine::Sonnet: return "sonnet";
        case ModelLine::Haiku: return "haiku";
        case ModelLine::Other: return "other";
        case ModelLine::None: return "none";
    }
    return "none";
}

ModelSelection selectNewestOpus(const std::vector<ListedClaudeModel>& models) {
    ModelSelection s;
    const ListedClaudeModel* best = nullptr;
    for (const auto& m : models) {
        if (m.lifecycle == "retired" || modelLineOf(m) != ModelLine::Opus) continue;
        if (!best || newer(m, *best)) best = &m;
    }
    if (!best) {
        s.reason = "no Opus model is available to this key";
        return s;
    }
    s.found = true;
    s.isOpus = true;
    s.model = *best;
    s.reason = "newest Opus model available to this key (by the provider's release date and list order)";
    return s;
}

ModelSelection selectBestAvailable(const std::vector<ListedClaudeModel>& models) {
    ModelSelection s;
    const ListedClaudeModel* best = nullptr;
    for (const auto& m : models) {
        if (m.lifecycle == "retired") continue;
        if (!best) {
            best = &m;
            continue;
        }
        const int ra = lineRank(modelLineOf(m)), rb = lineRank(modelLineOf(*best));
        if (ra < rb || (ra == rb && newer(m, *best))) best = &m;
    }
    if (!best) {
        s.reason = "no model is available to this key";
        return s;
    }
    s.found = true;
    s.model = *best;
    s.isOpus = modelLineOf(*best) == ModelLine::Opus;
    s.reason = "best available model: highest model line, then newest";
    return s;
}

ModelSelection selectPinnedModel(const std::vector<ListedClaudeModel>& models, std::string_view id) {
    ModelSelection s;
    const std::string_view want = trim(id);
    if (want.empty()) {
        s.reason = "no model is pinned";
        return s;
    }
    for (const auto& m : models) {
        if (m.id != want || m.lifecycle == "retired") continue;
        s.found = true;
        s.pinned = true;
        s.model = m;
        s.isOpus = modelLineOf(m) == ModelLine::Opus;
        s.reason = "pinned model chosen in the settings (the newest-Opus selection is not used)";
        return s;
    }
    s.reason = "the pinned model is not available to this key";
    return s;
}

void ClaudeConnector::setPinnedModel(std::string id) { pinned_ = std::string(trim(id)); }

std::string selectionReasonName(SelectionReason r) {
    switch (r) {
        case SelectionReason::None: return "none";
        case SelectionReason::Pinned: return "pinned";
        case SelectionReason::Newest: return "newest";
        case SelectionReason::BestAvailable: return "best_available";
    }
    return "none";
}

std::optional<SelectionReason> selectionReasonFromName(std::string_view name) {
    if (name == "none") return SelectionReason::None;
    if (name == "pinned") return SelectionReason::Pinned;
    if (name == "newest") return SelectionReason::Newest;
    if (name == "best_available") return SelectionReason::BestAvailable;
    return std::nullopt;
}

std::string unpinnedAnnouncement(std::string_view modelId) { return "model not pinned; using " + std::string(modelId); }

ModelSelectionRecord selectionRecordOf(const ModelSelection& s, bool bestAvailableAccepted) {
    ModelSelectionRecord r;
    if (!s.found) return r;
    r.model = s.model.id;
    r.reason = s.reason;
    if (s.pinned) {
        r.selection = SelectionReason::Pinned;
        r.pinnedModel = s.model.id;
        return r;
    }
    r.selection = bestAvailableAccepted ? SelectionReason::BestAvailable : SelectionReason::Newest;
    r.announcement = unpinnedAnnouncement(s.model.id);
    return r;
}

Json selectionRecordToJson(const ModelSelectionRecord& r) {
    return Json(JsonObject{{"selection", Json(selectionReasonName(r.selection))},
                           {"model", Json(r.model)},
                           {"pinned_model", Json(r.pinnedModel)},
                           {"reason", Json(r.reason)},
                           {"announcement", Json(r.announcement)},
                           {"capability_probe", Json(r.capabilityProbe)}});
}

Result<ModelSelectionRecord> selectionRecordFromJson(const Json& j) {
    using R = Result<ModelSelectionRecord>;
    if (!j.isObject()) return R::fail("audit.format", "the model selection is not an object");
    ModelSelectionRecord r;
    auto str = [&](const char* key, std::string& out) {
        if (!j.contains(key)) return true;
        if (!j[key].isString()) return false;
        out = j[key].asString();
        return true;
    };
    std::string sel = "none";
    if (!str("selection", sel) || !str("model", r.model) || !str("pinned_model", r.pinnedModel) || !str("reason", r.reason) ||
        !str("announcement", r.announcement) || !str("capability_probe", r.capabilityProbe))
        return R::fail("audit.format", "a model selection field is not a string");
    const auto reason = selectionReasonFromName(sel);
    if (!reason) return R::fail("audit.format", "unknown model selection '" + clip(sel, 32) + "'");
    r.selection = *reason;
    return r;
}

std::string connectErrorName(ConnectErrorKind k) {
    switch (k) {
        case ConnectErrorKind::None: return "none";
        case ConnectErrorKind::KeyFormat: return "key_format";
        case ConnectErrorKind::ConsentMissing: return "consent_missing";
        case ConnectErrorKind::InvalidKey: return "invalid_key";
        case ConnectErrorKind::NoAccess: return "no_access";
        case ConnectErrorKind::Network: return "network";
        case ConnectErrorKind::RateLimited: return "rate_limited";
        case ConnectErrorKind::ProviderError: return "provider_error";
        case ConnectErrorKind::Malformed: return "malformed";
        case ConnectErrorKind::NoOpus: return "no_opus";
        case ConnectErrorKind::NoModels: return "no_models";
        case ConnectErrorKind::StoreFailed: return "store_failed";
        case ConnectErrorKind::Cancelled: return "cancelled";
        case ConnectErrorKind::PinnedUnavailable: return "pinned_unavailable";
    }
    return "none";
}

std::string connectErrorMessage(ConnectErrorKind k) {
    switch (k) {
        case ConnectErrorKind::None: return "";
        case ConnectErrorKind::KeyFormat: return "This does not look like a Claude API key. Copy the whole key from the Claude Console and paste it again.";
        case ConnectErrorKind::ConsentMissing: return "Confirm that MidiGenesis may contact the Claude API before connecting. Nothing was sent.";
        case ConnectErrorKind::InvalidKey: return "Claude rejected this API key (invalid, revoked or expired). Check the key in the Claude Console and paste it again.";
        case ConnectErrorKind::NoAccess: return "This API key has no permission to list Claude models. Check the key's workspace and organization access in the Claude Console.";
        case ConnectErrorKind::Network: return "The Claude API could not be reached (network, secure connection or network policy). Check your connection and try again.";
        case ConnectErrorKind::RateLimited: return "Claude is rate limiting or busy right now. Wait a moment and press Connect again; nothing is retried automatically.";
        case ConnectErrorKind::ProviderError: return "The Claude API returned an error. Try again later; if it persists, check the Claude status page or your account.";
        case ConnectErrorKind::Malformed: return "The Claude model list could not be understood. Nothing was stored. Try again later.";
        case ConnectErrorKind::NoOpus: return "No Opus model is available to this key.";
        case ConnectErrorKind::NoModels: return "This key can use no Claude models. Check the key's workspace in the Claude Console.";
        case ConnectErrorKind::StoreFailed: return "The connection could not be saved securely (Windows Credential Manager or settings). Nothing was changed.";
        case ConnectErrorKind::Cancelled: return "Connecting was cancelled. Nothing was stored.";
        case ConnectErrorKind::PinnedUnavailable:
            return "The pinned model is not available to this key (not listed or retired). Nothing was stored and no other model was chosen. "
                   "Pin another model, or clear the pin to use the newest Opus.";
    }
    return "";
}

ConnectError makeConnectError(ConnectErrorKind k, std::string detail, int httpStatus) {
    ConnectError e;
    e.kind = k;
    e.code = "connect." + connectErrorName(k);
    e.message = connectErrorMessage(k);
    if (!detail.empty()) e.message += " " + detail;
    e.httpStatus = httpStatus;
    return e;
}

ConnectErrorKind classifyModelsFailure(const ProviderFailure& f) {
    switch (f.kind) {
        case FailureKind::None: return ConnectErrorKind::None;
        case FailureKind::Authentication:
        case FailureKind::CredentialMissing: return ConnectErrorKind::InvalidKey;
        case FailureKind::Permission: return ConnectErrorKind::NoAccess;
        case FailureKind::RateLimited:
        case FailureKind::Overloaded: return ConnectErrorKind::RateLimited;
        case FailureKind::Network:
        case FailureKind::Timeout:
        case FailureKind::PolicyRefused:
        case FailureKind::Offline: return ConnectErrorKind::Network;
        case FailureKind::Cancelled: return ConnectErrorKind::Cancelled;
        case FailureKind::MalformedResponse:
        case FailureKind::LimitExceeded: return ConnectErrorKind::Malformed;
        case FailureKind::ConsentRequired: return ConnectErrorKind::ConsentMissing;
        default: break;
    }
    if (f.httpStatus == 401) return ConnectErrorKind::InvalidKey;
    if (f.httpStatus == 403) return ConnectErrorKind::NoAccess;
    if (f.httpStatus == 429 || f.httpStatus == 529) return ConnectErrorKind::RateLimited;
    return ConnectErrorKind::ProviderError;
}

ValidationOutcome ClaudeConnector::validate(std::string_view key, bool consentAccepted, const std::atomic<bool>& cancel) const {
    ValidationOutcome out;
    out.mockTransport = models_.isMock();
    auto shaped = validateKeyShape(key);
    if (!shaped.ok()) {
        out.error = makeConnectError(ConnectErrorKind::KeyFormat);
        out.error.message = shaped.error().message;  // fixed text, never the key
        out.error.reason = keyShapeIssueName(keyShapeIssue(key));  // MG-1300: typed cause, before any request
        return out;
    }
    const std::string k = shaped.value();
    if (!consentAccepted) {
        out.error = makeConnectError(ConnectErrorKind::ConsentMissing);
        return out;
    }
    std::string after;
    for (int pageNo = 0;; ++pageNo) {
        if (cancel.load()) {
            out.error = makeConnectError(ConnectErrorKind::Cancelled);
            return out;
        }
        if (pageNo >= kMaxModelsPages) {
            out.error = makeConnectError(ConnectErrorKind::Malformed, "(the list did not end after " + std::to_string(kMaxModelsPages) + " pages)");
            return out;
        }
        ++out.requests;
        auto resp = models_.fetchPage(k, after, cancel);
        if (resp.failure.kind != FailureKind::None) {
            const auto kind = classifyModelsFailure(resp.failure);
            out.error = makeConnectError(kind == ConnectErrorKind::None ? ConnectErrorKind::ProviderError : kind, {}, resp.failure.httpStatus);
            out.error.message = redacted(out.error.message, k);
            return out;
        }
        auto page = parseModelsPage(resp.body, static_cast<int>(out.models.size()));
        resp.body.clear();
        if (!page.ok()) {
            out.error = makeConnectError(ConnectErrorKind::Malformed);
            return out;
        }
        ++out.pages;
        auto& p = page.value();
        for (auto& m : p.models) out.models.push_back(std::move(m));
        if (!p.hasMore) break;
        after = p.lastId;
    }
    if (out.models.empty()) {
        out.error = makeConnectError(ConnectErrorKind::NoModels);
        return out;
    }
    if (!pinned_.empty()) {
        out.selection = selectPinnedModel(out.models, pinned_);
        if (out.selection.found) {
            out.ok = true;
            return out;
        }
        out.error = makeConnectError(ConnectErrorKind::PinnedUnavailable, "(pinned: " + redacted(pinned_, k) + ")");
        return out;
    }
    out.selection = selectNewestOpus(out.models);
    if (out.selection.found) {
        out.ok = true;
        return out;
    }
    out.selection = selectBestAvailable(out.models);
    if (!out.selection.found) {
        out.error = makeConnectError(ConnectErrorKind::NoModels);
        return out;
    }
    out.error = makeConnectError(ConnectErrorKind::NoOpus, "Best available: " + out.selection.model.displayName + " (" + out.selection.model.id +
                                                               "). Use it instead?");
    return out;
}

ConnectResult ClaudeConnector::commit(std::string_view key, const ValidationOutcome& v, bool acceptAlternative, KeyCustody custody) {
    ConnectResult r;
    r.mockTransport = v.mockTransport;
    const bool usable = v.ok || (acceptAlternative && v.error.kind == ConnectErrorKind::NoOpus && v.selection.found);
    if (!usable) {
        r.error = v.error.kind == ConnectErrorKind::None ? makeConnectError(ConnectErrorKind::ProviderError) : v.error;
        r.statusText = r.error.message;
        return r;
    }
    auto shaped = validateKeyShape(key);
    if (!shaped.ok()) {
        r.error = makeConnectError(ConnectErrorKind::KeyFormat);
        r.statusText = r.error.message;
        return r;
    }
    const std::string k = shaped.value();
    const auto& m = v.selection.model;
    auto failStep = [&](const Error& e, bool rollback) {
        const std::string why = "(" + redacted(e.code + ": " + e.message, k) + ")";
        r.error = e.code == kConnectConsentWithdrawn ? makeConnectError(ConnectErrorKind::Cancelled, "(" + redacted(e.message, k) + ")")  // MG-5303
                                                     : makeConnectError(ConnectErrorKind::StoreFailed, why);
        if (rollback)
            if (const auto back = commit_.rollback(); !back.ok()) {  // MG-4855
                r.error = makeConnectError(ConnectErrorKind::StoreFailed);
                r.error.reason = "not_put_back";
                r.offersSession = false;
                r.error.message = "The connection could not be saved, and not everything could be put back: " + redacted(back.error().message, k) + ". " + why;
            }
        r.statusText = r.error.message;
        return r;
    };
    if (auto s = commit_.yesStands(m); !s.ok()) return failStep(s.error(), false);  // MG-5303: nothing is stored yet
    commit_.keepModelList(v.models);  // MG-2576: kept with the settings by applyProfile
    const bool session = custody == KeyCustody::SessionOnly;
    if (auto s = session ? commit_.beginSessionOnly() : commit_.storeKey(k); !s.ok()) {
        r.offersSession = !session && commit_.keyStoreRefused();
        return failStep(s.error(), true);
    }
    if (auto s = commit_.recordConsent(m); !s.ok()) return failStep(s.error(), true);
    if (auto s = commit_.applyProfile(m); !s.ok()) return failStep(s.error(), true);
    if (auto s = session ? commit_.keepForSession(k) : commit_.storedKeyEntered(); !s.ok()) return failStep(s.error(), true);
    r.connected = true;
    r.sessionOnly = session;
    r.model = m;
    r.isOpus = v.selection.isOpus;
    r.pinned = v.selection.pinned;
    r.notices = commit_.notices();
    // MG-657: tie the run to its model version; an unpinned run announces its model before any call.
    r.selection = selectionRecordOf(v.selection, !v.ok);
    r.announcement = r.selection.announcement;
    if (!r.announcement.empty()) r.notices.insert(r.notices.begin(), r.announcement);
    if (session) r.notices.insert(r.notices.begin(), kSessionOnlyKeyText);
    r.statusText = "Connected: " + m.displayName;
    if (r.pinned) r.statusText += " (pinned model " + m.id + ")";
    else if (!r.isOpus) r.statusText += " (not an Opus model: no Opus model is available to this key)";
    return r;
}

ConnectResult ClaudeConnector::connect(std::string_view key, bool consentAccepted, const std::atomic<bool>& cancel, bool acceptAlternative) {
    if (consentAccepted) commit_.noteYes();
    const auto v = validate(key, consentAccepted, cancel);
    return commit(key, v, acceptAlternative);
}

}  // namespace mg::ai
