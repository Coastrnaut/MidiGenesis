# Contract: include/midigenesis/ai/provider_profile.h (mg_core)

```cpp
namespace mg::ai {
inline constexpr std::size_t kMaxProviderProfiles = 256;
struct ProfileCapabilities { bool remote, toolUse, structuredOutput, streaming; int maxOutputTokens, contextTokens; };
struct ProviderProfile { std::string id; ProviderKind kind; std::string origin, model, label; ProfileCapabilities caps; };
struct ProfileReference { std::string id; ProviderKind kind; std::string origin, model; };

Result<std::string> canonicalOrigin(std::string_view url);
std::string deriveProfileId(ProviderKind kind, std::string_view origin, std::string_view model);
Result<ProviderProfile> makeProviderProfile(ProviderKind kind, std::string_view endpointUrl, std::string_view model,
                                            ProfileCapabilities caps, std::string_view label = {});
const ProviderProfile& offlineProviderProfile();
Result<bool> validateProviderProfile(const ProviderProfile& p);
ProfileReference referenceTo(const ProviderProfile& p);
Json profileToJson(const ProviderProfile&); Result<ProviderProfile> profileFromJson(const Json&);
Json referenceToJson(const ProfileReference&); Result<ProfileReference> referenceFromJson(const Json&);
Json referencesToJson(const std::vector<ProfileReference>&); Result<std::vector<ProfileReference>> referencesFromJson(const Json&);
std::string describeMissingProfile(const ProfileReference& r);

class ProviderProfileRegistry {
public:
    ProviderProfileRegistry();                       // contains the offline profile
    Result<bool> add(ProviderProfile p);             // validates; replaces same id
    const ProviderProfile* find(std::string_view id) const;
    bool remove(std::string_view id);                // the offline profile cannot be removed
    const std::vector<ProviderProfile>& all() const;
    Json toJson() const; static Result<ProviderProfileRegistry> fromJson(const Json&);
};
struct MissingProfile { ProfileReference reference; std::string message; };
struct ProfileResolution { std::vector<ProviderProfile> resolved; std::vector<MissingProfile> missing; bool ok() const; };
ProfileResolution resolveReferences(const std::vector<ProfileReference>& refs, const ProviderProfileRegistry& reg);
}
```

Qt adapter (`include/midigenesis/qt/provider_profiles.h`):
`Result<mg::ai::ProviderProfile> profileFromSettings(const ProviderSettings&)`, `mg::ai::ProviderProfileRegistry loadProviderProfiles(QSettings&)`, `void saveProviderProfiles(QSettings&, const mg::ai::ProviderProfileRegistry&)`.
