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
// The song's view preference scope that holds the consent anchor (and, written by older builds, version 1 rows).
inline constexpr const char* kSongConsentScope = "studio.consent";
inline constexpr const char* kSongConsentAnchorKey = "anchor";
// MG-1196: the version of the consent text a provider grant was given under. Local servers on this computer: version 2
// names the whole plan that `studio critique s5a` sends; a grant without a version (1) was given under the earlier text,
// does not cover that content and is asked for again. Every other destination stays at version 1.
inline constexpr int kConsentTextVersion = 1;
inline constexpr int kLocalConsentTextVersion = 2;
inline constexpr const char* kLegacySongConsentFormat = "mg.studio.consent";
// MG-2530: the rights statement a provider grant can carry: the person confirmed they may send imported or third-party
// material (a song read from a MIDI file or a song text). The same statement MG-3449 asks for per request
// (ai::sendrights::kStatementVersion). Stored as `rights` only when set, so a plain grant is written as before.
inline constexpr const char* kConsentRightsStatement = "send-rights-v1";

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
    int textVersion = kConsentTextVersion;  // written to the file only when above 1
    std::string rights;                      // MG-2530: "" or the confirmed rights statement; written only when set
    // both
    std::string actor;       // cli | studio
    std::string recordedAt;  // UTC text
    std::string source;      // recorded | imported
};

struct ConsentImportMarker {
    std::string item;  // song:<project>:<scope>:<16 hex> | settings:<legacy key>
    std::string importedAt;
};

// MG-1290: what the person answered when asked whether they may use and send a song's imported material. A record of its
// own: it is never permission to send, and permission to send is never this answer. One per song (project id and consent
// anchor) and import source; kept when consent is revoked, removed only by clearRightsAnswer.
struct RightsAnswer {
    std::string project;
    std::string anchor;
    std::string origin;      // the song's import source: smf-import | song-text-import
    bool yes = false;
    std::string statement;   // the statement that was asked (kConsentRightsStatement)
    std::string actor;       // cli | studio
    std::string recordedAt;  // UTC text
};

struct ConsentSnapshot {
    std::vector<ConsentGrant> grants;
    std::vector<ConsentImportMarker> imports;
    std::vector<RightsAnswer> rightsAnswers;  // MG-1290: written to the file only when there is one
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

    // Provider grants (studio window). A grant given under an older consent text than `textVersion` is not found.
    Result<std::optional<ConsentGrant>> findProvider(std::string_view provider, std::string_view destination, std::string_view model,
                                                     int textVersion = kConsentTextVersion) const;
    Status recordProvider(std::string_view provider, std::string_view destination, std::string_view model, std::string_view actor,
                          UtcTime at, std::string_view source = "recorded", std::string_view importMarker = {},
                          int textVersion = kConsentTextVersion, std::string_view rights = {});
    Status revokeProvider(std::string_view provider, std::string_view destination, std::string_view model);
    Status revokeAll();  // every grant; markers stay
    Result<std::vector<ConsentGrant>> providerGrants() const;  // sorted by provider, destination, model

private:
    std::filesystem::path path_;
    ConsentStoreOptions options_;
};

// MG-2530: does this grant cover the request's material? The person's own material: any grant. Imported or third-party
// material: only a grant carrying the current rights statement (an unknown or older statement does not cover it).
bool consentCoversMaterial(const ConsentGrant& grant, bool importedMaterial);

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

// MG-1290: record (replacing an earlier answer), read and clear the rights answer. `origin` is the import source read from
// the song itself (ai::sendrights::materialOf). None of them reads or changes a grant. Errors: ws.consent.not_imported
// (empty origin), ws.consent.actor, ws.consent.store_*, ws.store.* (anchor write).
Status recordRightsAnswer(ConsentStoreFile& store, WorkspaceService& song, std::string_view origin, bool yes, std::string_view actor, UtcTime at);
Result<std::optional<RightsAnswer>> findRightsAnswer(const ConsentStoreFile& store, WorkspaceService& song, std::string_view origin);
Status clearRightsAnswer(ConsentStoreFile& store, WorkspaceService& song, std::string_view origin);

// The import marker of a version 1 row (exposed for tests).
std::string legacySongMarker(std::string_view project, std::string_view scope, std::string_view rowText);

}  // namespace mg::ws
