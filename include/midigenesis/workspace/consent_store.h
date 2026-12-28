#pragma once
// One consent store for the studio CLI and the studio window (MG-896). Contract:
// specs/896-mg-896-one-consent-store-for-the-studio-cli-and/contracts/consent-store.md.
// One per-user JSON file (schema mg.consent.store/1) is the store of record for consent recorded through either route:
//   song grants     - scope mock|replay of the studio CLI, bound to a song's project id AND its consent anchor (a random,
//                     non-secret token in the song's view preferences), so a pinned run that mints the same project id
//                     again never inherits an older song's grant; MG-4218: and to the song's place (fingerprints of its
//                     folder path and of its database file's identity), so a copy, a restored backup, an unpacked
//                     archive or a moved song (which carry the anchor) asks again;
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
// MG-1196: the number of the consent text a provider grant was given under. A grant with a lower number is asked for again.
// MG-4437: raise the number whenever the text changes, to a number that no text has had; test_consent_dialog holds each text
// beside its number. A grant of one kind of recipient never counts for another: the provider and the address differ.
//   Claude API and other approved servers: 1 first text, 4 names the parts of a request and the tools (MG-2528) and
//     says that a song with a part marked private is never sent (MG-4342).
//   A server on this computer: 1 first text, 2 names the whole plan that `studio critique s5a` sends (MG-1196), 5 as 4.
inline constexpr int kConsentTextVersion = 4;
inline constexpr int kLocalConsentTextVersion = 5;
// MG-2334: a model server on another computer of the local network: the text names that computer and, over http, that
// the request travels unencrypted; grants given under 1 or 2 are asked for again. The text had the parts and tools from its start.
inline constexpr int kLanConsentTextVersion = 3;
// MG-4437: a stored grant without a number was given under the first text. This stays 1, whatever the numbers above become.
inline constexpr int kFirstConsentTextVersion = 1;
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
    // MG-4218: the song's place when the grant was recorded or first used (SongPlace pathKey and fileKey); both empty
    // for a grant of an older build or of a song held in memory. Written to the file only when set.
    std::string place;
    std::string file;
    // provider
    std::string provider;
    std::string destination;
    std::string model;
    int textVersion = kFirstConsentTextVersion;  // written to the file only when above 1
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
// The per-user settings folder of MidiGenesis (<APPDATA>/MidiGenesis, with the fallbacks above); also holds the name list (MG-4149).
std::filesystem::path userSettingsFolder();
// MG-5234: from now on that is this folder, and the environment variables of the consent record and the name list are not
// asked (the studio with a profile of its own). Called once at the start; empty = as above.
void setUserSettingsFolder(std::optional<std::filesystem::path> folder);
bool userSettingsFolderIsSet();
// An environment setting as a path; not set or empty = no value.
std::optional<std::filesystem::path> environmentPath(const char* name);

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

// MG-4218: where a song lives. pathKey = SHA-256 hex of comparablePath(folder); fileKey = SHA-256 hex of the identity
// of folder/<databaseFileName>. Both empty = no place known (a song held in memory): checks then match as before.
// fileKnown false: the file system gives no creation time (some Linux file systems), so the place is matched on the
// path and the device and inode number only; consent show flags it ("file unknown") and nothing is refused for it.
struct SongPlace {
    std::string pathKey;
    std::string fileKey;
    bool fileKnown = true;
    bool known() const { return !pathKey.empty(); }
};
// MG-4218 test hook: replaces the file identity songPlaceOf reads (null = the platform's). Tests only.
using SongFileIdentityForTest = std::function<std::optional<std::string>(const std::filesystem::path& db, bool* complete)>;
void setSongFileIdentityForTest(SongFileIdentityForTest fn);
// The same for the look at whether the database file is there (null = the file system's own answer). Tests only.
using SongFileStatusForTest = std::function<std::filesystem::file_status(const std::filesystem::path& db, std::error_code& ec)>;
void setSongFileStatusForTest(SongFileStatusForTest fn);
inline constexpr const char* kSongDatabaseFileName = "workspace.sqlite";  // the same name as ws::kDatabaseFileName (Qt side)
// An empty folder text, or a folder without the database file: an empty place. A database file whose identity cannot
// be read, or any file system error other than "not there": ws.consent.place (callers treat it as no consent).
Result<SongPlace> songPlaceOf(const std::string& folderUtf8, const std::string& databaseFileName = kSongDatabaseFileName);
// MG-4218: why a song shows no consent although its song has one at another place.
inline constexpr const char* kConsentNoteMoved = "moved";
inline constexpr const char* kConsentNoteCopy = "copy";
std::string consentNoteSentence(std::string_view note);  // the sentence for the person; empty for an empty note

// The song's consent anchor, if it has one.
Result<std::optional<std::string>> songConsentAnchor(WorkspaceService& song);

// Records a song grant (scope mock|replay); makes the song's anchor first when it has none. MG-4218: the grant carries
// `place`; it replaces only a grant of the same song at the same place (another place's grant and an old grant without a
// place, which may be the original's, stay). Errors: ws.consent.scope, ws.consent.store_*, ws.store.* (anchor write).
Status recordSongConsent(ConsentStoreFile& store, WorkspaceService& song, std::string_view scope, std::string_view actor, UtcTime at,
                         const SongPlace& place = {});

// MG-4218 rule: may a song grant recorded before MG-4218 (no place) cover a song? Only for the scopes that send nothing
// to anyone (mock and replay): such a grant cannot tell the original song from a copy made before it was first used. A
// scope that reaches a real provider, if one is ever added to song grants, must be asked again: false for every other
// scope.
bool oldSongConsentMayCover(std::string_view scope);

// The song grant for `scope`, or nullopt. A valid version 1 row of an older build is imported once first (needs
// allowImport and a writable song; the anchor is made then). Without allowImport (dry run) a pending import gives
// nullopt. Errors (callers treat every error as "no consent"): ws.consent.store_damaged, ws.consent.store_busy,
// ws.consent.store_io, ws.store.* (anchor write during an import).
// MG-4218: with a known place, a grant with a place covers only that place, and a grant without one (older build) covers
// when oldSongConsentMayCover(scope) and, with allowImport, is tied to this place (until then a copy carries it too). When the song has grants only at other places, `note` (if given) is set
// to kConsentNoteMoved (the same database file at another path) or kConsentNoteCopy. Without a place: as before.
Result<std::optional<ConsentGrant>> findSongConsent(ConsentStoreFile& store, WorkspaceService& song, std::string_view scope,
                                                    bool allowImport, UtcTime importAt, const SongPlace& place = {},
                                                    std::string* note = nullptr);

// MG-1290: record (replacing an earlier answer), read and clear the rights answer. `origin` is the import source read from
// the song itself (ai::sendrights::materialOf). None of them reads or changes a grant. Errors: ws.consent.not_imported
// (empty origin), ws.consent.actor, ws.consent.store_*, ws.store.* (anchor write).
Status recordRightsAnswer(ConsentStoreFile& store, WorkspaceService& song, std::string_view origin, bool yes, std::string_view actor, UtcTime at);
Result<std::optional<RightsAnswer>> findRightsAnswer(const ConsentStoreFile& store, WorkspaceService& song, std::string_view origin);
Status clearRightsAnswer(ConsentStoreFile& store, WorkspaceService& song, std::string_view origin);

// The import marker of a version 1 row (exposed for tests).
std::string legacySongMarker(std::string_view project, std::string_view scope, std::string_view rowText);

}  // namespace mg::ws
