#pragma once
// One consent store for the studio CLI and the studio window (MG-896). Contract:
// specs/896-mg-896-one-consent-store-for-the-studio-cli-and/contracts/consent-store.md.
// One per-user JSON file (schema mg.consent.store/1) is the store of record for consent recorded through either route:
//   song grants     - scope mock|replay of the studio CLI, bound to a song's project id AND its consent anchor (a random,
//                     non-secret token in the song's view preferences), so a pinned run that mints the same project id
//                     again never inherits an older song's grant;
//   provider grants - provider|destination|model of the studio window (user-wide, persistent only; session grants stay
//                     in the window's memory).
// Legacy grants (version 1 CLI rows in a song, the window's old settings keys) are imported once; an import marker keeps
// a revoked grant from coming back. A damaged store yields no grant (fail closed) and is never overwritten. Writes
// replace the file atomically under a lock file with a bounded wait. The store holds no credentials, keys, prompts or
// personal paths. Part of mg_core: no Qt, no network.
#include <chrono>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

class WorkspaceService;

inline constexpr const char* kConsentStoreSchema = "mg.consent.store/1";
inline constexpr const char* kConsentStoreEnv = "MIDIGENESIS_CONSENT_STORE";
inline constexpr const char* kConsentStoreFileName = "consent-store.json";
// MG-1227: a provider grant given while only statistics are shared is stored under the provider name plus this text, so
// it never allows sending notes. A grant for sharing notes also covers statistics only (less is sent).
inline constexpr const char* kStatisticsOnlyGrantSuffix = " (statistics only)";
// The song's view preference scope that holds the consent anchor (and, written by older builds, version 1 rows).
inline constexpr const char* kSongConsentScope = "studio.consent";
inline constexpr const char* kSongConsentAnchorKey = "anchor";
inline constexpr const char* kLegacySongConsentFormat = "mg.studio.consent";

struct ConsentGrant {
    std::string kind;  // "song" | "provider"
    // song
    std::string project;
    std::string anchor;
    std::string scope;  // mock | replay
    // provider
    std::string provider;
    std::string destination;
    std::string model;
    // both
    std::string actor;       // cli | studio
    std::string recordedAt;  // UTC text
    std::string source;      // recorded | imported
};

struct ConsentImportMarker {
    std::string item;  // song:<project>:<scope>:<16 hex> | settings:<legacy key>
    std::string importedAt;
};

struct ConsentSnapshot {
    std::vector<ConsentGrant> grants;
    std::vector<ConsentImportMarker> imports;
    bool hasImport(std::string_view item) const;
};

struct ConsentStoreOptions {
    std::chrono::milliseconds lockWait{5000};
    std::chrono::milliseconds lockStep{25};
    std::chrono::seconds staleLock{60};
};

// Store location: consent-store.json beside an explicit settings file of the studio window (tests and portable setups);
// else MIDIGENESIS_CONSENT_STORE when set; else <APPDATA>/MidiGenesis/consent-store.json (LOCALAPPDATA, then HOME, as fallbacks).
std::filesystem::path resolveConsentStorePath(const std::string& settingsFileUtf8 = {});

class ConsentStoreFile {
public:
    explicit ConsentStoreFile(std::filesystem::path path, ConsentStoreOptions options = {});
    const std::filesystem::path& path() const { return path_; }

    // A missing file is an empty store. Errors: ws.consent.store_damaged, ws.consent.store_io.
    Result<ConsentSnapshot> load() const;
    // Runs `change` on a fresh snapshot under the lock and replaces the file atomically when it returns ok.
    // Errors: ws.consent.store_damaged (file untouched), ws.consent.store_busy, ws.consent.store_io, or change's error.
    Status update(const std::function<Status(ConsentSnapshot&)>& change);

    // Provider grants (studio window).
    Result<std::optional<ConsentGrant>> findProvider(std::string_view provider, std::string_view destination, std::string_view model) const;
    Status recordProvider(std::string_view provider, std::string_view destination, std::string_view model, std::string_view actor,
                          UtcTime at, std::string_view source = "recorded", std::string_view importMarker = {});
    Status revokeProvider(std::string_view provider, std::string_view destination, std::string_view model);
    Status revokeAll();  // every grant; markers stay
    Result<std::vector<ConsentGrant>> providerGrants() const;  // sorted by provider, destination, model

private:
    std::filesystem::path path_;
    ConsentStoreOptions options_;
};

// The song's consent anchor, if it has one.
Result<std::optional<std::string>> songConsentAnchor(WorkspaceService& song);

// Records a song grant (scope mock|replay); makes the song's anchor first when it has none.
// Errors: ws.consent.scope, ws.consent.store_*, ws.store.* (anchor write).
Status recordSongConsent(ConsentStoreFile& store, WorkspaceService& song, std::string_view scope, std::string_view actor, UtcTime at);

// The song grant for `scope`, or nullopt. A valid version 1 row of an older build is imported once first (needs
// allowImport and a writable song; the anchor is made then). Without allowImport (dry run) a pending import gives
// nullopt. Errors (callers treat every error as "no consent"): ws.consent.store_damaged, ws.consent.store_busy,
// ws.consent.store_io, ws.store.* (anchor write during an import).
Result<std::optional<ConsentGrant>> findSongConsent(ConsentStoreFile& store, WorkspaceService& song, std::string_view scope,
                                                    bool allowImport, UtcTime importAt);

// The import marker of a version 1 row (exposed for tests).
std::string legacySongMarker(std::string_view project, std::string_view scope, std::string_view rowText);

}  // namespace mg::ws
