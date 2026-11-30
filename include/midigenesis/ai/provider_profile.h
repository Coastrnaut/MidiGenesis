#pragma once
// Provider profile IDs (MG-483). Pure C++20 in the composition core: no Qt, no network, no I/O. A provider profile
// names one exact provider configuration without any secret: an opaque stable id, the provider kind, the endpoint
// origin (RFC 6454: scheme, host, port; never a path, query or user info), the model and informational capabilities
// from the user's configuration. Projects and task records store only profile references (id plus the descriptive
// fields), so a song never carries an API key, token, e-mail address or file path, and a profile that is missing on
// another computer can be explained and resolved by the user. Nothing here contacts a provider.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

inline constexpr std::size_t kMaxProviderProfiles = 256;
inline constexpr std::size_t kMaxProfileModelLength = 128;
inline constexpr std::size_t kMaxProfileLabelLength = 80;
inline constexpr int kProviderProfileFormatVersion = 1;

// Informational capabilities as configured by the user (MG-172/MG-178); the adapter still validates every request.
struct ProfileCapabilities {
    bool remote = false;
    bool toolUse = false;
    bool structuredOutput = false;
    bool streaming = false;
    int maxOutputTokens = 0;  // 0 = unknown
    int contextTokens = 0;    // 0 = unknown
};

struct ProviderProfile {
    std::string id;  // "pp_" + 16 lowercase hex = deriveProfileId(kind, origin, model)
    ProviderKind kind = ProviderKind::Offline;
    std::string origin;  // canonical origin; empty for offline
    std::string model;
    std::string label;
    ProfileCapabilities caps;
};

// What a project or task record stores: descriptive and nonsecret, so a missing profile can be explained.
struct ProfileReference {
    std::string id;
    ProviderKind kind = ProviderKind::Offline;
    std::string origin;
    std::string model;
};

// RFC 6454 origin: lower-case scheme (http/https) and host, the default port omitted, a base path dropped. Codes:
// profile.origin_scheme, profile.origin_host, profile.origin_port, profile.origin_userinfo, profile.origin_query.
Result<std::string> canonicalOrigin(std::string_view url);
// "pp_" + the first 16 hex digits of SHA-256("midigenesis.provider-profile/v1\n<kind>\n<origin>\n<model>").
std::string deriveProfileId(ProviderKind kind, std::string_view origin, std::string_view model);
// Validates and builds a profile. Codes: profile.kind (Mock or unknown), profile.model, profile.label, profile.secret
// (a key, token, e-mail or path in the model or label), and the origin codes above. Offline ignores url and model.
Result<ProviderProfile> makeProviderProfile(ProviderKind kind, std::string_view endpointUrl, std::string_view model, ProfileCapabilities caps,
                                            std::string_view label = {});
// The built-in offline (native algorithms) profile; always resolvable.
const ProviderProfile& offlineProviderProfile();
// Re-checks every rule including id == deriveProfileId(...) (code profile.id on mismatch).
Result<bool> validateProviderProfile(const ProviderProfile& p);
ProfileReference referenceTo(const ProviderProfile& p);
Result<bool> validateProfileReference(const ProfileReference& r);

// JSON. Unknown keys are ignored; a key that looks like a secret (key, token, secret, password, authorization) is
// refused (profile.secret_field); wrong types give profile.json.
Json profileToJson(const ProviderProfile& p);
Result<ProviderProfile> profileFromJson(const Json& j);
Json referenceToJson(const ProfileReference& r);
Result<ProfileReference> referenceFromJson(const Json& j);
Json referencesToJson(const std::vector<ProfileReference>& refs);
Result<std::vector<ProfileReference>> referencesFromJson(const Json& j);

// "Provider profile pp_... (<kind> at <origin>, model <model>) is not configured on this computer. ..." with the action.
std::string describeMissingProfile(const ProfileReference& r);

class ProviderProfileRegistry {
public:
    ProviderProfileRegistry();  // contains the offline profile
    Result<bool> add(ProviderProfile p);  // validates; replaces an existing id; profile.too_many beyond the limit
    const ProviderProfile* find(std::string_view id) const;
    bool remove(std::string_view id);  // false for the offline profile or an unknown id
    const std::vector<ProviderProfile>& all() const { return profiles_; }
    Json toJson() const;  // {"version":1,"profiles":[...]}
    static Result<ProviderProfileRegistry> fromJson(const Json& j);  // all or nothing

private:
    std::vector<ProviderProfile> profiles_;
};

struct MissingProfile {
    ProfileReference reference;
    std::string message;
};
struct ProfileResolution {
    std::vector<ProviderProfile> resolved;
    std::vector<MissingProfile> missing;
    bool ok() const { return missing.empty(); }
};
// Resolves each reference by id; never substitutes another profile.
ProfileResolution resolveReferences(const std::vector<ProfileReference>& refs, const ProviderProfileRegistry& reg);

}  // namespace mg::ai
