// MG-298: provider smoke evidence classification (see include/midigenesis/ai/smoke_evidence.h).
#include "midigenesis/ai/smoke_evidence.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace mg::ai {
namespace {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Field lookup for an arm: the arm object first, then the top level.
struct ArmView {
    const Json& top;
    const Json* arm = nullptr;
    const Json& get(std::string_view key) const {
        if (arm && arm->isObject() && arm->contains(key)) return (*arm)[key];
        return top[key];
    }
    std::string str(std::string_view key) const { return get(key).isString() ? get(key).asString() : std::string(); }
};

bool isHex40(const std::string& s) {
    if (s.size() != 40) return false;
    return std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

bool isUtcTimestamp(const std::string& s) {
    // YYYY-MM-DDTHH:MM:SSZ
    if (s.size() != 20) return false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        switch (i) {
            case 4: case 7: if (c != '-') return false; break;
            case 10: if (c != 'T') return false; break;
            case 13: case 16: if (c != ':') return false; break;
            case 19: if (c != 'Z') return false; break;
            default: if (c < '0' || c > '9') return false;
        }
    }
    return true;
}

struct Url {
    std::string scheme, host;
    bool ok = false;
};
Url parseUrl(const std::string& u) {
    Url out;
    const auto p = u.find("://");
    if (p == std::string::npos) return out;
    out.scheme = lower(u.substr(0, p));
    std::string rest = u.substr(p + 3);
    const auto slash = rest.find_first_of("/?#");
    std::string authority = slash == std::string::npos ? rest : rest.substr(0, slash);
    if (authority.find('@') != std::string::npos) return out;  // user info never counts
    if (!authority.empty() && authority[0] == '[') {
        const auto close = authority.find(']');
        if (close == std::string::npos) return out;
        out.host = lower(authority.substr(1, close - 1));
    } else {
        const auto colon = authority.find(':');
        out.host = lower(colon == std::string::npos ? authority : authority.substr(0, colon));
    }
    out.ok = !out.host.empty() && (out.scheme == "http" || out.scheme == "https");
    return out;
}
bool isLoopbackHost(const std::string& h) {
    if (h == "localhost" || h == "::1") return true;
    return h.rfind("127.", 0) == 0;
}

const char* const kMarkerWords[] = {"mock", "fake", "stub", "scripted", "replay:"};
const char* const kIdentityFields[] = {"provider", "provider_kind", "provider_name", "model", "plan_source"};
const char* const kSendFields[] = {"response_model", "request_id"};

void scanText(const std::string& field, const std::string& value, std::vector<std::string>& markers) {
    const std::string v = lower(value);
    for (const char* w : kMarkerWords)
        if (v.find(w) != std::string::npos) {
            markers.push_back(field + " contains '" + w + "'");
            return;
        }
}

bool truthy(const Json& j) { return j.isBool() && j.asBool(); }

const Json* armObject(const Json& evidence, std::string_view selector) {
    if (selector.empty()) return nullptr;
    if (selector.rfind("runs[", 0) == 0 && selector.back() == ']') {
        const std::string idx(selector.substr(5, selector.size() - 6));
        if (idx.empty() || !std::all_of(idx.begin(), idx.end(), [](char c) { return c >= '0' && c <= '9'; }) || idx.size() > 4) return nullptr;
        const auto& runs = evidence["runs"];
        const std::size_t i = static_cast<std::size_t>(std::stoul(idx));
        if (!runs.isArray() || i >= runs.size()) return nullptr;
        return &runs.asArray()[i];
    }
    const auto& o = evidence[selector];
    return o.isObject() ? &o : nullptr;
}

}  // namespace

std::string smokeKindName(SmokeKind k) {
    switch (k) {
        case SmokeKind::Real: return "real";
        case SmokeKind::Mock: return "mock";
        case SmokeKind::Invalid: return "invalid";
    }
    return "invalid";
}
std::optional<SmokeKind> parseSmokeKind(std::string_view s) {
    if (s == "real") return SmokeKind::Real;
    if (s == "mock") return SmokeKind::Mock;
    if (s == "invalid") return SmokeKind::Invalid;
    return std::nullopt;
}
std::string smokeReachName(SmokeReach r) {
    switch (r) {
        case SmokeReach::Local: return "local";
        case SmokeReach::Remote: return "remote";
        case SmokeReach::Unknown: return "unknown";
    }
    return "unknown";
}
const std::vector<std::string>& knownRemoteProviderHosts() {
    static const std::vector<std::string> hosts{"api.anthropic.com"};
    return hosts;
}

std::vector<std::string> smokeArmSelectors(const Json& evidence) {
    std::vector<std::string> out;
    if (!evidence.isObject()) return {""};
    const auto& runs = evidence["runs"];
    if (runs.isArray() && runs.size() > 0) {
        for (std::size_t i = 0; i < runs.size() && out.size() < kMaxSmokeArms; ++i) out.push_back("runs[" + std::to_string(i) + "]");
        return out;
    }
    for (const char* name : {"claude", "local"}) {
        const auto& o = evidence[name];
        if (o.isObject() && o.contains("endpoint")) out.push_back(name);
    }
    if (out.empty()) out.push_back("");
    return out;
}

SmokeClassification classifySmokeArm(const Json& evidence, std::string_view selector) {
    SmokeClassification c;
    c.selector = std::string(selector);
    if (!evidence.isObject()) {
        c.reasons.push_back("evidence is not a JSON object");
        return c;
    }
    if (evidence["smoke_kind"].isString()) c.selfDeclared = parseSmokeKind(evidence["smoke_kind"].asString());
    const Json* arm = armObject(evidence, selector);
    if (!selector.empty() && !arm) {
        c.reasons.push_back("arm '" + c.selector + "' not found");
        return c;
    }
    const ArmView v{evidence, arm};
    c.model = v.str("model");
    c.endpoint = v.str("endpoint");

    // ---- mock markers (any one makes the arm mock) ----
    auto& m = c.markers;
    if (c.selfDeclared == SmokeKind::Mock) m.push_back("smoke_kind is 'mock'");
    if (evidence["smoke_kind"].isString() && !c.selfDeclared) m.push_back("smoke_kind is not a known kind");
    for (const char* f : {"is_mock", "mock", "isMock"})
        if (truthy(v.get(f)) || truthy(evidence[f])) m.push_back(std::string(f) + " is true");
    if (!v.str("harness").empty() || !evidence["harness"].asString().empty())
        m.push_back("harness '" + (v.str("harness").empty() ? evidence["harness"].asString() : v.str("harness")) + "'");
    for (const char* f : kIdentityFields) scanText(f, v.str(f), m);
    const auto& sends = v.get("sends");
    if (sends.isArray())
        for (const auto& s : sends.asArray())
            for (const char* f : kSendFields)
                if (s[f].isString()) scanText(std::string("sends.") + f, s[f].asString(), m);
    const Url url = parseUrl(c.endpoint);
    const std::string provider = lower(v.str("provider"));
    const bool claudeProvider = provider == "claude" || (arm && c.selector == "claude");
    if (url.ok && isLoopbackHost(url.host) && claudeProvider)
        m.push_back("Claude provider on a loopback endpoint (only a fake server answers Claude there)");
    if (!m.empty()) {
        c.kind = SmokeKind::Mock;
        return c;
    }

    // ---- structural rules for a real run ----
    auto& r = c.reasons;
    if (!isHex40(evidence["revision"].asString())) r.push_back("revision is not a 40-character lowercase hex commit");
    if (!isUtcTimestamp(evidence["timestamp_utc"].asString())) r.push_back("timestamp_utc is not YYYY-MM-DDTHH:MM:SSZ");
    if (v.str("status") != "completed") r.push_back("status is not 'completed'");
    if (c.model.empty()) r.push_back("no configured model");
    const auto& scan = evidence["key_material_scan"];
    if (!scan.isNull() && scan.asString() != "clean") r.push_back("key_material_scan is not 'clean'");
    const std::string mode = v.str("network_mode");
    if (!url.ok) {
        r.push_back("endpoint is not an http(s) URL without user info");
    } else if (url.scheme == "https" && std::find(knownRemoteProviderHosts().begin(), knownRemoteProviderHosts().end(), url.host) !=
                                            knownRemoteProviderHosts().end()) {
        c.reach = SmokeReach::Remote;
        if (mode != "remote") r.push_back("remote endpoint without network_mode 'remote'");
    } else if (isLoopbackHost(url.host)) {
        c.reach = SmokeReach::Local;
        if (mode != "local") r.push_back("loopback endpoint without network_mode 'local'");
    } else {
        r.push_back("endpoint is neither HTTPS on a known provider host nor loopback");
    }
    int good = 0;
    if (!sends.isArray() || sends.size() == 0) {
        r.push_back("no recorded sends");
    } else {
        for (const auto& s : sends.asArray()) {
            if (!truthy(s["ok"])) continue;
            if (!truthy(s["usage_reported"])) {
                r.push_back("a successful send without reported usage");
                continue;
            }
            const std::string rm = s["response_model"].asString();
            if (rm.empty()) {
                r.push_back("a successful send without a response model");
                continue;
            }
            if (c.reach == SmokeReach::Remote && s["request_id"].asString().empty()) {
                r.push_back("a successful remote send without a provider request id");
                continue;
            }
            if (c.reach == SmokeReach::Local && rm != c.model) {
                r.push_back("local response model '" + rm + "' differs from the configured model");
                continue;
            }
            ++good;
        }
        if (good == 0 && r.empty()) r.push_back("no successful send");
    }
    if (r.empty() && good > 0) {
        c.kind = SmokeKind::Real;
        r.push_back(std::to_string(good) + " successful exchange(s) with reported usage, " + smokeReachName(c.reach) + " endpoint, model " + c.model);
    } else {
        c.kind = SmokeKind::Invalid;
        if (r.empty()) r.push_back("no successful send");
    }
    return c;
}

std::vector<SmokeClassification> classifySmokeEvidence(const Json& evidence) {
    std::vector<SmokeClassification> out;
    for (const auto& s : smokeArmSelectors(evidence)) out.push_back(classifySmokeArm(evidence, s));
    return out;
}

std::vector<SmokeClassification> classifySmokeEvidenceText(std::string_view text) {
    SmokeClassification bad;
    if (text.size() > kMaxSmokeEvidenceBytes) {
        bad.reasons.push_back("evidence larger than " + std::to_string(kMaxSmokeEvidenceBytes) + " bytes");
        return {bad};
    }
    Json::Limits lim;
    lim.maxBytes = kMaxSmokeEvidenceBytes;
    lim.maxDepth = 64;
    auto j = Json::parse(text, lim);
    if (!j.ok()) {
        bad.reasons.push_back("not valid JSON: " + j.error().code);
        return {bad};
    }
    if (!j.value().isObject()) {
        bad.reasons.push_back("evidence is not a JSON object");
        return {bad};
    }
    return classifySmokeEvidence(j.value());
}

SmokeVerdict checkDeclaredKind(const SmokeClassification& c, SmokeKind declared) {
    const std::string got = smokeKindName(c.kind);
    if (c.selfDeclared && *c.selfDeclared != declared)
        return {"refused", "smoke.label_conflict",
                "record declares itself " + smokeKindName(*c.selfDeclared) + " but is listed as " + smokeKindName(declared)};
    if (declared == SmokeKind::Real && c.kind == SmokeKind::Mock)
        return {"refused", "smoke.mock_labelled_real", "labelled real but mock: " + (c.markers.empty() ? std::string("mock") : c.markers.front())};
    if (declared == SmokeKind::Real && c.kind == SmokeKind::Invalid)
        return {"refused", "smoke.invalid_labelled_real", "labelled real but not a complete real run: " + (c.reasons.empty() ? std::string() : c.reasons.front())};
    if (declared != SmokeKind::Real && c.kind == SmokeKind::Real)
        return {"warning", "smoke.under_claimed", "has a complete real shape but is listed as " + smokeKindName(declared)};
    if (declared != c.kind) return {"warning", "smoke.kind_mismatch", "listed as " + smokeKindName(declared) + ", classified " + got};
    return {"ok", "smoke.ok", "classified " + got};
}

Result<std::vector<SmokeManifestEntry>> parseSmokeManifest(const Json& manifest) {
    auto fail = [](const std::string& m) { return Result<std::vector<SmokeManifestEntry>>::fail("smoke.manifest", m); };
    if (!manifest.isObject() || manifest["format"].asString() != "midigenesis.smoke-manifest") return fail("format must be midigenesis.smoke-manifest");
    if (manifest["version"].asInt() != 1) return fail("unsupported version");
    const auto& entries = manifest["entries"];
    if (!entries.isArray()) return fail("entries must be an array");
    std::vector<SmokeManifestEntry> out;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries.asArray()[i];
        const std::string where = "entries[" + std::to_string(i) + "]";
        SmokeManifestEntry m;
        m.path = e["path"].asString();
        if (m.path.empty() || m.path.find("..") != std::string::npos || m.path.find('\\') != std::string::npos || m.path[0] == '/' ||
            m.path.find(':') != std::string::npos)
            return fail(where + ": path must be repository-relative with forward slashes");
        const auto k = parseSmokeKind(e["declared"].asString());
        if (!k) return fail(where + ": declared must be real, mock or invalid");
        m.declared = *k;
        m.arms = e["arms"].isString() ? e["arms"].asString() : "*";
        m.required = e["required"].isBool() ? e["required"].asBool() : true;
        m.note = e["note"].asString();
        out.push_back(std::move(m));
    }
    return out;
}

std::string SmokeReport::text() const {
    std::ostringstream o;
    for (const auto& l : lines) {
        o << l.verdict << "  " << l.path;
        if (!l.selector.empty()) o << " " << l.selector;
        o << " declared=" << l.declared << " classified=" << l.classified;
        if (!l.reach.empty() && l.reach != "unknown") o << " (" << l.reach << ")";
        if (!l.code.empty()) o << " " << l.code;
        if (!l.detail.empty()) o << ": " << l.detail;
        o << "\n";
    }
    o << "smoke summary: real=" << real << " mock=" << mock << " invalid=" << invalid << " refused=" << refused << " warnings=" << warnings
      << " missing_required=" << missingRequired << " absent_optional=" << absentOptional << (ok() ? " -> OK" : " -> FAIL") << "\n";
    return o.str();
}

SmokeReport runSmokeManifest(const std::vector<SmokeManifestEntry>& entries, const EvidenceReader& read) {
    SmokeReport rep;
    for (const auto& e : entries) {
        const auto text = read ? read(e.path) : std::nullopt;
        if (!text) {
            SmokeReportLine l{e.path, "", smokeKindName(e.declared), e.required ? "missing" : "absent", "", e.required ? "missing" : "absent",
                              e.required ? "smoke.missing" : "", e.required ? "required evidence not found" : "optional evidence not present"};
            if (e.required) ++rep.missingRequired;
            else ++rep.absentOptional;
            rep.lines.push_back(std::move(l));
            continue;
        }
        int matched = 0;
        for (const auto& c : classifySmokeEvidenceText(*text)) {
            if (e.arms != "*" && c.selector != e.arms) continue;
            ++matched;
            const auto v = checkDeclaredKind(c, e.declared);
            SmokeReportLine l{e.path, c.selector, smokeKindName(e.declared), smokeKindName(c.kind), smokeReachName(c.reach), v.verdict, v.code,
                              c.kind == SmokeKind::Mock ? (c.markers.empty() ? std::string() : c.markers.front())
                                                         : (c.reasons.empty() ? std::string() : c.reasons.front())};
            if (c.kind == SmokeKind::Real) ++rep.real;
            else if (c.kind == SmokeKind::Mock) ++rep.mock;
            else ++rep.invalid;
            if (v.verdict == "refused") ++rep.refused;
            if (v.verdict == "warning") ++rep.warnings;
            rep.lines.push_back(std::move(l));
        }
        if (matched == 0) {
            rep.lines.push_back({e.path, e.arms, smokeKindName(e.declared), "missing", "", "missing", "smoke.arm_missing", "no arm matches '" + e.arms + "'"});
            ++rep.missingRequired;
        }
    }
    return rep;
}

}  // namespace mg::ai
