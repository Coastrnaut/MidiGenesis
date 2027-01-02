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
// MG-4365: a withdrawal is an entry of its own beside this file (consent_withdrawals.h). A stored grant counts only while
// no later withdrawal covers it, whatever an older state of this file says.
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/consent_withdrawals.h"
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
    // MG-4365: the last withdrawal known when the grant was stored; written only when above 0. A new yes carries
    // kAfterAtStoring until update() stores it. An imported grant keeps 0: given before every withdrawal.
    std::int64_t after = 0;
    Json unknown{};  // MG-4794: members of the entry this build doesn't know; written back unchanged, never read as consent
};
inline constexpr std::int64_t kAfterAtStoring = -1;

struct ConsentImportMarker {
    std::string item;  // song:<project>:<scope>:<16 hex> | settings:<legacy key>
    std::string importedAt;
    Json unknown{};  // MG-4794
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
    Json unknown{};          // MG-4794
};

struct ConsentSnapshot {
    std::vector<ConsentGrant> grants;
    std::vector<ConsentImportMarker> imports;
    std::vector<RightsAnswer> rightsAnswers;  // MG-1290: written to the file only when there is one
    // MG-4794: what this build can't read, in the file's order: whole entries of the three lists, and the file's other members.
    // An update writes them back unchanged; none of them is ever consent, an answer or an import mark here.
    std::vector<Json> unreadGrants, unreadImports, unreadAnswers;
    Json unknown{};
    bool hasImport(std::string_view item) const;
};

struct ConsentStoreOptions {
    std::chrono::milliseconds lockWait{5000};
    std::chrono::milliseconds lockStep{25};
    std::chrono::seconds staleLock{60};
    // Tests only (MG-4642): called when this writer has found a lock too old, first (false) before its second look, then (true)
    // between that look and the removal, while no other program may take a lock away.
    std::function<void(bool looked)> atTakeover{};
};

// Store location: consent-store.json beside an explicit settings file of the studio window (tests and portable setups);
// else MIDIGENESIS_CONSENT_STORE when set; else <APPDATA>/MidiGenesis/consent-store.json (LOCALAPPDATA, then HOME, as fallbacks).
std::filesystem::path resolveConsentStorePath(const std::string& settingsFileUtf8 = {});
// Without a settings file: was that place given (by a profile or by MIDIGENESIS_CONSENT_STORE), so that it is not the user's own?
bool consentPlaceIsGiven();
// The per-user settings folder of MidiGenesis (<APPDATA>/MidiGenesis, with the fallbacks above); also holds the name list (MG-4149).
std::filesystem::path userSettingsFolder();
// MG-5234: from now on that is this folder, and the environment variables of the consent record and the name list are not
// asked (the studio with a profile of its own). Called once at the start; empty = as above.
void setUserSettingsFolder(std::optional<std::filesystem::path> folder);
bool userSettingsFolderIsSet();
// MG-4365: the studio's own data folder of this user (Qt's AppDataLocation), where the songs' consents for the AI verbs
// (claude-api) and for Claude Code (claude-cli) lie. A window with a settings file of its own keeps them beside that file.
std::filesystem::path studioDataFolder();
// The songs whose consent in `cliRouteFile` (claude-cli/cli-route.json) nothing took back; nullopt: the file can't be read. For
// counting only: whether such a consent fits today's text, version and model is the studio's question.
std::optional<int> countClaudeCodeConsents(const std::filesystem::path& cliRouteFile, const std::filesystem::path& consentStoreFile);
// An environment setting as a path; not set or empty = no value.
std::optional<std::filesystem::path> environmentPath(const char* name);

class ConsentStoreFile {
public:
    explicit ConsentStoreFile(std::filesystem::path path, ConsentStoreOptions options = {});
    const std::filesystem::path& path() const { return path_; }

    // The grants that count now, the import markers and the rights answers. A missing file is an empty store. Errors:
    // ws.consent.store_damaged, ws.consent.store_io, ws.consent.withdrawals_unreadable (no consent counts then).
    // `held`: another program has the file in use. Wait: tried again for up to lockWait. GiveUp: ws.consent.store_io at once;
    // for what is read before a withdrawal, because nothing may delay that.
    enum class WhenHeld { Wait, GiveUp };
    Result<ConsentSnapshot> load(WhenHeld held = WhenHeld::Wait) const;
    // The whole file, without asking whether a grant still counts. Only for the rights answers and the import markers,
    // which no withdrawal covers, and for counting what a withdrawal takes back. Never a consent.
    Result<ConsentSnapshot> loadWithoutWithdrawals(WhenHeld held = WhenHeld::Wait) const;
    // Runs `change` on a fresh snapshot (the grants that count) under the lock and replaces the file atomically when it
    // returns ok. A grant that was taken back leaves the file; one in doubt stays in it and still does not count.
    // Errors: ws.consent.store_damaged (file untouched), ws.consent.store_busy (also: the lock was taken over while this
    // program stood still), ws.consent.store_io, ws.consent.withdrawals_unreadable and ws.consent.withdrawal_not_stored
    // (a new grant can't be stored), or change's error.
    // `yes` (MG-5303): when the person said yes to the new grants; without it, now, before any wait.
    Status update(const std::function<Status(ConsentSnapshot&)>& change, const std::optional<YesMoment>& yes = std::nullopt);

    // MG-4365: takes back what `w` covers. `stored`: the entry in the record of withdrawals; no lock is needed for it, and
    // only with it the person may be told that the consent was withdrawn. `cleared`: whether the old grants left this file
    // too; with a stored entry they do not count any more in any case. When `stored` failed, only leaving the file ends them
    // for other programs and after a restart. `inForce` is called between the two: the withdrawal holds in this program in any
    // case, and in every other one when it was stored; clearing the file can still wait for another program.
    struct Withdrawn {
        Status stored = okStatus();
        Status cleared = okStatus();
    };
    Withdrawn withdraw(const Withdrawal& w, const std::function<void()>& inForce = {});
    // The highest note of the grants in the file, read once without waiting; 0 when it can't be read. For the numbers of
    // the record of withdrawals.
    std::int64_t highestNote() const;
    // The record of withdrawals of this consent place, one object for the whole program.
    ConsentWithdrawals& withdrawals() const { return *withdrawals_; }

    // Provider grants (studio window). A grant given under an older consent text than `textVersion` is not found.
    Result<std::optional<ConsentGrant>> findProvider(std::string_view provider, std::string_view destination, std::string_view model,
                                                     int textVersion = kConsentTextVersion, WhenHeld held = WhenHeld::Wait) const;
    Status recordProvider(std::string_view provider, std::string_view destination, std::string_view model, std::string_view actor,
                          UtcTime at, std::string_view source = "recorded", std::string_view importMarker = {},
                          int textVersion = kConsentTextVersion, std::string_view rights = {}, const std::optional<YesMoment>& yes = std::nullopt);
    // withdraw() for one provider grant and for everything; the first error of the two steps. Markers and answers stay.
    Status revokeProvider(std::string_view provider, std::string_view destination, std::string_view model, std::string_view actor = "studio");
    Status revokeAll(std::string_view actor = "studio");
    // The undo of a grant that this program has just stored (connecting failed half-way). No withdrawal by the person: it
    // writes no entry and touches no other grant. `recordedAt`: only the grant of that moment, not a later one of another window.
    Status forgetProvider(std::string_view provider, std::string_view destination, std::string_view model, std::string_view recordedAt = {});
    Result<std::vector<ConsentGrant>> providerGrants() const;  // sorted by provider, destination, model

private:
    Result<ConsentSnapshot> readFile(WhenHeld held) const;
    // update(), and the grants that `remove` covers leave the file whatever the record of withdrawals says.
    Status rewrite(const std::function<Status(ConsentSnapshot&)>& change, const Withdrawal* remove, const std::optional<YesMoment>& yes = std::nullopt);

    std::filesystem::path path_;
    ConsentStoreOptions options_;
    std::shared_ptr<ConsentWithdrawals> withdrawals_;
};

// MG-4365: what a stored grant lets out, for the rule of consent_withdrawals.h.
ConsentSubject subjectOf(const ConsentGrant& grant);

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
// MG-4855 test hook: asked after a change has replaced the store's file; its error is reported as the change's, although the change
// is in the file (null = no fault). Tests only.
using ConsentSavedForTest = std::function<Status()>;
void setConsentSavedForTest(ConsentSavedForTest fn);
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
