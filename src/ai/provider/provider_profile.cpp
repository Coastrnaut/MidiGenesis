// Provider profile IDs (MG-483): see include/midigenesis/ai/provider_profile.h. No Qt, no network, no I/O.
#include "midigenesis/ai/provider_profile.h"

#include <algorithm>
#include <cctype>
#include <optional>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {

Error err(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

std::string lower(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

bool isAlnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

std::optional<ProviderKind> kindFromName(std::string_view n) {
    for (auto k : {ProviderKind::Offline, ProviderKind::LocalCompatible, ProviderKind::Claude})
        if (providerKindName(k) == n) return k;
    return std::nullopt;
}

// A JSON key that looks like it holds a credential. The capability counters are known, nonsecret names.
bool secretLikeKey(const std::string& key) {
    if (key == "maxOutputTokens" || key == "contextTokens") return false;
    const std::string k = lower(key);
    for (const char* w : {"key", "token", "secret", "password", "passwd", "authorization", "credential", "bearer"})
        if (k.find(w) != std::string::npos) return true;
    return false;
}
std::optional<Error> secretKeysIn(const Json& obj) {
    if (!obj.isObject()) return std::nullopt;
    for (const auto& [k, v] : obj.asObject()) {
        if (secretLikeKey(k)) return err("profile.secret_field", "a provider profile never contains a field named like a credential ('" + k + "')");
        if (auto e = secretKeysIn(v)) return e;
    }
    return std::nullopt;
}

// Secret, e-mail or (optionally) path text as detected by the MG-179 redaction rules.
bool containsSensitive(std::string_view text, bool checkPaths) {
    RedactionReport rep;
    (void)redactText(text, PrivacyPolicy{}, &rep);
    return rep.secrets > 0 || rep.emails > 0 || (checkPaths && rep.paths > 0);
}

std::optional<Error> checkModel(std::string_view m) {
    if (!m.empty() && (m.front() == '/' || m.front() == '\\'))
        return err("profile.secret", "the model id looks like a file path; profiles never store paths");
    if (m.empty() || m.size() > kMaxProfileModelLength || !isAlnum(m.front()))
        return err("profile.model", "the model id must be 1-128 characters starting with a letter or digit");
    for (char c : m)
        if (!(isAlnum(c) || c == '.' || c == '_' || c == ':' || c == '/' || c == '@' || c == '-'))
            return err("profile.model", "the model id may contain only letters, digits and . _ : / @ -");
    // Model ids legitimately contain '/' (e.g. qwen/qwen3.8-27b); a drive-letter start is a path, never a model id.
    if (m.size() >= 3 && std::isalpha(static_cast<unsigned char>(m[0])) && m[1] == ':' && (m[2] == '/' || m[2] == '\\'))
        return err("profile.secret", "the model id looks like a file path; profiles never store paths");
    if (containsSensitive(m, false)) return err("profile.secret", "the model id looks like a key, token or e-mail address; profiles never store them");
    return std::nullopt;
}
std::optional<Error> checkLabel(std::string_view l) {
    if (l.size() > kMaxProfileLabelLength) return err("profile.label", "the label must be at most 80 characters");
    if (containsSensitive(l, true)) return err("profile.secret", "the label contains a key, token, e-mail address or path; profiles never store them");
    return std::nullopt;
}
std::optional<Error> checkCaps(const ProfileCapabilities& c) {
    if (c.maxOutputTokens < 0 || c.contextTokens < 0) return err("profile.json", "capability limits must not be negative");
    return std::nullopt;
}

Result<bool> checkIdentity(ProviderKind kind, const std::string& id, const std::string& origin, const std::string& model) {
    if (kind != ProviderKind::Offline && kind != ProviderKind::LocalCompatible && kind != ProviderKind::Claude)
        return err("profile.kind", "a provider profile is offline, local-compatible or claude");
    if (kind == ProviderKind::Offline) {
        if (id != offlineProviderProfile().id || !origin.empty() || model != offlineProviderProfile().model)
            return err("profile.id", "the offline profile has a fixed identity");
        return true;
    }
    auto o = canonicalOrigin(origin);
    if (!o) return o.error();
    if (o.value() != origin) return err("profile.id", "the origin is not in canonical form");
    if (auto e = checkModel(model)) return *e;
    if (id != deriveProfileId(kind, origin, model))
        return err("profile.id", "the profile id does not match its provider kind, origin and model (tampered or corrupted)");
    return true;
}

}  // namespace

// ---------------- identity ----------------
Result<std::string> canonicalOrigin(std::string_view url) {
    const auto sep = url.find("://");
    if (sep == std::string_view::npos) return err("profile.origin_scheme", "the endpoint must start with http:// or https://");
    const std::string scheme = lower(url.substr(0, sep));
    if (scheme != "http" && scheme != "https") return err("profile.origin_scheme", "only http and https endpoints can be provider profiles");
    std::string_view rest = url.substr(sep + 3);
    if (rest.find('?') != std::string_view::npos || rest.find('#') != std::string_view::npos)
        return err("profile.origin_query", "a provider endpoint must not contain a query or fragment (they can carry tokens)");
    const auto slash = rest.find('/');
    const std::string_view authority = rest.substr(0, slash);
    if (authority.find('@') != std::string_view::npos)
        return err("profile.origin_userinfo", "a provider endpoint must not contain user information (credentials)");
    std::string host;
    std::string_view portText;
    if (!authority.empty() && authority.front() == '[') {
        const auto close = authority.find(']');
        if (close == std::string_view::npos) return err("profile.origin_host", "malformed IPv6 host");
        host = lower(authority.substr(0, close + 1));
        for (char c : host.substr(1, host.size() - 2))
            if (!(std::isxdigit(static_cast<unsigned char>(c)) || c == ':' || c == '.')) return err("profile.origin_host", "malformed IPv6 host");
        if (close + 1 < authority.size()) {
            if (authority[close + 1] != ':') return err("profile.origin_host", "malformed host");
            portText = authority.substr(close + 2);
        }
    } else {
        const auto colon = authority.rfind(':');
        host = lower(authority.substr(0, colon));
        if (colon != std::string_view::npos) portText = authority.substr(colon + 1);
        for (char c : host)
            if (!(isAlnum(c) || c == '.' || c == '-')) return err("profile.origin_host", "the endpoint host contains invalid characters");
    }
    if (host.empty() || host == "[]") return err("profile.origin_host", "the endpoint has no host");
    int port = scheme == "https" ? 443 : 80;
    const int defaultPort = port;
    if (!portText.empty()) {
        if (portText.size() > 5) return err("profile.origin_port", "invalid port");
        port = 0;
        for (char c : portText) {
            if (!std::isdigit(static_cast<unsigned char>(c))) return err("profile.origin_port", "invalid port");
            port = port * 10 + (c - '0');
        }
        if (port < 1 || port > 65535) return err("profile.origin_port", "invalid port");
    }
    std::string out = scheme + "://" + host;
    if (port != defaultPort) out += ":" + std::to_string(port);
    return out;
}

std::string deriveProfileId(ProviderKind kind, std::string_view origin, std::string_view model) {
    const std::string canonical = "midigenesis.provider-profile/v1\n" + providerKindName(kind) + "\n" + std::string(origin) + "\n" + std::string(model);
    return "pp_" + sha256Hex(canonical).substr(0, 16);
}

const ProviderProfile& offlineProviderProfile() {
    static const ProviderProfile p = [] {
        ProviderProfile o;
        o.kind = ProviderKind::Offline;
        o.model = "algorithmic";
        o.label = "Offline (native algorithms)";
        o.id = deriveProfileId(ProviderKind::Offline, "", o.model);
        return o;
    }();
    return p;
}

Result<ProviderProfile> makeProviderProfile(ProviderKind kind, std::string_view endpointUrl, std::string_view model, ProfileCapabilities caps,
                                            std::string_view label) {
    if (kind == ProviderKind::Offline) return offlineProviderProfile();
    if (kind != ProviderKind::LocalCompatible && kind != ProviderKind::Claude)
        return err("profile.kind", "a provider profile is offline, local-compatible or claude (mock providers have no profile)");
    if (auto e = checkModel(model)) return *e;
    if (auto e = checkLabel(label)) return *e;
    if (auto e = checkCaps(caps)) return *e;
    auto origin = canonicalOrigin(endpointUrl);
    if (!origin) return origin.error();
    ProviderProfile p;
    p.kind = kind;
    p.origin = origin.value();
    p.model = std::string(model);
    p.label = std::string(label);
    p.caps = caps;
    p.id = deriveProfileId(kind, p.origin, p.model);
    return p;
}

Result<bool> validateProviderProfile(const ProviderProfile& p) {
    if (auto r = checkIdentity(p.kind, p.id, p.origin, p.model); !r) return r;
    if (auto e = checkLabel(p.label)) return *e;
    if (auto e = checkCaps(p.caps)) return *e;
    return true;
}

ProfileReference referenceTo(const ProviderProfile& p) { return ProfileReference{p.id, p.kind, p.origin, p.model}; }
Result<bool> validateProfileReference(const ProfileReference& r) { return checkIdentity(r.kind, r.id, r.origin, r.model); }

// ---------------- JSON ----------------
Json profileToJson(const ProviderProfile& p) {
    Json caps = Json::object();
    caps["remote"] = p.caps.remote;
    caps["toolUse"] = p.caps.toolUse;
    caps["structuredOutput"] = p.caps.structuredOutput;
    caps["streaming"] = p.caps.streaming;
    caps["maxOutputTokens"] = p.caps.maxOutputTokens;
    caps["contextTokens"] = p.caps.contextTokens;
    Json j = Json::object();
    j["id"] = p.id;
    j["kind"] = providerKindName(p.kind);
    j["origin"] = p.origin;
    j["model"] = p.model;
    j["label"] = p.label;
    j["capabilities"] = caps;
    return j;
}

namespace {
Result<ProfileReference> referenceFields(const Json& j) {
    if (!j.isObject()) return err("profile.json", "a provider profile must be a JSON object");
    if (auto e = secretKeysIn(j)) return *e;
    for (const char* k : {"id", "kind", "origin", "model"})
        if (!j[k].isString()) return err("profile.json", std::string("missing or non-text field '") + k + "'");
    auto kind = kindFromName(j["kind"].asString());
    // MG-4128: the stored text is never repeated (it can hold anything, a key included).
    if (!kind) return err("profile.kind", "unknown provider kind (a provider profile is offline, local-compatible or claude)");
    ProfileReference r{j["id"].asString(), *kind, j["origin"].asString(), j["model"].asString()};
    if (auto v = validateProfileReference(r); !v) return v.error();
    return r;
}
}  // namespace

Result<ProviderProfile> profileFromJson(const Json& j) {
    auto r = referenceFields(j);
    if (!r) return r.error();
    ProviderProfile p;
    p.id = r.value().id;
    p.kind = r.value().kind;
    p.origin = r.value().origin;
    p.model = r.value().model;
    if (j.contains("label")) {
        if (!j["label"].isString()) return err("profile.json", "the label must be text");
        p.label = j["label"].asString();
    }
    const Json& c = j["capabilities"];
    if (!c.isNull()) {
        if (!c.isObject()) return err("profile.json", "capabilities must be an object");
        for (const char* b : {"remote", "toolUse", "structuredOutput", "streaming"})
            if (c.contains(b) && !c[b].isBool()) return err("profile.json", std::string("capability '") + b + "' must be true or false");
        for (const char* n : {"maxOutputTokens", "contextTokens"})
            if (c.contains(n) && !c[n].isInt()) return err("profile.json", std::string("capability '") + n + "' must be an integer");
        p.caps.remote = c["remote"].asBool();
        p.caps.toolUse = c["toolUse"].asBool();
        p.caps.structuredOutput = c["structuredOutput"].asBool();
        p.caps.streaming = c["streaming"].asBool();
        p.caps.maxOutputTokens = static_cast<int>(std::clamp<std::int64_t>(c["maxOutputTokens"].asInt(), -1, 1 << 30));
        p.caps.contextTokens = static_cast<int>(std::clamp<std::int64_t>(c["contextTokens"].asInt(), -1, 1 << 30));
    }
    if (auto v = validateProviderProfile(p); !v) return v.error();
    return p;
}

Json referenceToJson(const ProfileReference& r) {
    Json j = Json::object();
    j["id"] = r.id;
    j["kind"] = providerKindName(r.kind);
    j["origin"] = r.origin;
    j["model"] = r.model;
    return j;
}
Result<ProfileReference> referenceFromJson(const Json& j) { return referenceFields(j); }

Json referencesToJson(const std::vector<ProfileReference>& refs) {
    Json a = Json::array();
    for (const auto& r : refs) a.push(referenceToJson(r));
    return a;
}
Result<std::vector<ProfileReference>> referencesFromJson(const Json& j) {
    if (!j.isArray()) return err("profile.json", "profile references must be a JSON array");
    if (j.size() > kMaxProviderProfiles * 4) return err("profile.too_many", "too many profile references");
    std::vector<ProfileReference> out;
    for (const auto& e : j.asArray()) {
        auto r = referenceFromJson(e);
        if (!r) return r.error();
        out.push_back(r.value());
    }
    return out;
}

std::string describeMissingProfile(const ProfileReference& r) {
    const std::string where = r.origin.empty() ? std::string() : " at " + r.origin;
    return "Provider profile " + r.id + " (" + providerKindName(r.kind) + where + ", model " + r.model +
           ") is not configured on this computer. Configure this provider and model in the Provider studio, or assign the affected roles to "
           "another provider or to offline; the affected work stays offline until then.";
}

// ---------------- registry ----------------
ProviderProfileRegistry::ProviderProfileRegistry() { profiles_.push_back(offlineProviderProfile()); }

Result<bool> ProviderProfileRegistry::add(ProviderProfile p) {
    if (auto v = validateProviderProfile(p); !v) return v;
    for (auto& e : profiles_)
        if (e.id == p.id) {
            if (p.kind == ProviderKind::Offline) return true;  // the built-in offline profile stays as is
            e = std::move(p);
            return true;
        }
    if (profiles_.size() >= kMaxProviderProfiles) return err("profile.too_many", "at most 256 provider profiles can be configured");
    profiles_.push_back(std::move(p));
    return true;
}

const ProviderProfile* ProviderProfileRegistry::find(std::string_view id) const {
    for (const auto& p : profiles_)
        if (p.id == id) return &p;
    return nullptr;
}

bool ProviderProfileRegistry::remove(std::string_view id) {
    if (id == offlineProviderProfile().id) return false;
    const auto it = std::find_if(profiles_.begin(), profiles_.end(), [&](const ProviderProfile& p) { return p.id == id; });
    if (it == profiles_.end()) return false;
    profiles_.erase(it);
    return true;
}

Json ProviderProfileRegistry::toJson() const {
    Json a = Json::array();
    for (const auto& p : profiles_) a.push(profileToJson(p));
    Json j = Json::object();
    j["version"] = kProviderProfileFormatVersion;
    j["profiles"] = a;
    return j;
}

Result<ProviderProfileRegistry> ProviderProfileRegistry::fromJson(const Json& j) {
    if (!j.isObject() || j["version"].asInt(-1) != kProviderProfileFormatVersion || !j["profiles"].isArray())
        return err("profile.json", "unsupported provider profile registry format");
    if (j["profiles"].size() > kMaxProviderProfiles) return err("profile.too_many", "at most 256 provider profiles can be configured");
    ProviderProfileRegistry reg;
    for (const auto& e : j["profiles"].asArray()) {
        auto p = profileFromJson(e);
        if (!p) return p.error();
        if (auto a = reg.add(p.value()); !a) return a.error();
    }
    return reg;
}

ProfileResolution resolveReferences(const std::vector<ProfileReference>& refs, const ProviderProfileRegistry& reg) {
    ProfileResolution out;
    for (const auto& r : refs) {
        if (const auto* p = reg.find(r.id)) {
            out.resolved.push_back(*p);
            continue;
        }
        out.missing.push_back(MissingProfile{r, describeMissingProfile(r)});
    }
    return out;
}

}  // namespace mg::ai
