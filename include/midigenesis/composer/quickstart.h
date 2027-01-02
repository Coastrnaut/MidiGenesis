#pragma once
// Quick-start flow (MG-448). Contract: specs/448-mg-448-quick-start-flow/contracts/quickstart.md.
// The new-song wizard's Qt-free logic: the versioned pre-creation draft "mg.composer.quickstart/1" (title, MG-447
// brief, provider profile reference, parent folder, plan-now flag) that the host keeps per user so cancelling never
// loses what was typed; the proposed folder name (Windows naming rules: reserved characters, device names, trailing
// spaces/periods); the location check (pure string analysis plus caller-supplied facts about the target; blocking
// problems versus warnings for network shares and synchronised folders); provider options over the MG-483 registry
// (offline first and default; choosing a profile contacts nothing); the per-song provider choice record
// "mg.composer.provider/1" (draft key "composer.provider", a profile reference only, never a credential); the step
// machine Brief -> Provider -> Location -> Review; and storeNewSongDrafts(), which stores the brief and the provider
// choice of a newly created workspace in ONE checkpoint before anything may be generated. Nothing here creates folders
// or contacts a provider. Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/song_location.h"
#include "midigenesis/workspace/service.h"

namespace mg::composer {

inline constexpr const char* kQuickStartSchema = "mg.composer.quickstart/1";
inline constexpr const char* kProviderChoiceSchema = "mg.composer.provider/1";
inline constexpr const char* kProviderDraftKey = "composer.provider";
inline constexpr std::size_t kMaxTitleBytes = 128;
inline constexpr std::size_t kMaxParentBytes = 1024;
inline constexpr std::size_t kMaxFolderChars = 80;       // characters (UTF-8 code points) of a proposed folder name
inline constexpr std::size_t kMaxFolderBytes = 128;  // MG-1615: bytes of a proposed folder name; Linux and macOS allow 255 per name
inline constexpr std::size_t kMaxWorkspacePathBytes = 240;  // parent + separator + folder; leaves room for the database file
inline constexpr const char* kUntitledFolder = "Untitled song";

struct QuickStartDraft {
    std::string title;
    SongBrief brief;
    ai::ProfileReference provider = ai::referenceTo(ai::offlineProviderProfile());
    std::string parent;  // folder in which the song folder is created
    bool planNow = true;
    bool operator==(const QuickStartDraft& o) const;
};

// MG-4498: true when the title, the location or a text of the brief looks like an access key. Such a draft is kept nowhere.
bool quickStartHoldsKey(const QuickStartDraft& d);
std::string quickStartKeyIssue(const QuickStartDraft& d);  // which text it is (briefKeyIssue); empty without a key
// Every key in the title, the location and the brief replaced by kKeyMark; everything else stays.
QuickStartDraft withoutKeys(QuickStartDraft d);
// The same for the raw JSON text of a kept draft that parseQuickStart refuses.
std::string unreadableDraftWithoutKeys(std::string_view text);
bool unreadableDraftHoldsKey(std::string_view text);  // is there one?
std::string quickStartToText(const QuickStartDraft& d);
// Errors: composer.quickstart.json, .schema, .unknown, .field, .limit (and composer.brief.* / profile.* of the parts).
Result<QuickStartDraft> parseQuickStart(std::string_view text);
// MG-4932: what the wizard shows again. A title, folder or brief text over its limit is kept whole and its error (the code and
// words of parseQuickStart) is added to `overLimit`; everything else is refused as above. The steps still refuse such a text.
Result<QuickStartDraft> parseKeptQuickStart(std::string_view text, std::vector<Error>& overLimit);

// ---------------- location ----------------
std::string proposeFolderName(std::string_view title);

struct LocationFacts {
    bool targetExists = false;
    bool targetNonEmpty = false;
    bool targetIsWorkspace = false;  // the target already holds a song workspace database
};
struct LocationNote {
    std::string code;     // composer.location.*
    std::string message;  // one sentence
};
struct LocationCheck {
    std::string folder;
    std::string path;  // parent + '\' + folder (parent's trailing separators removed)
    std::vector<LocationNote> problems;  // relative | empty | chars | reserved | too_long | occupied | workspace_exists
    std::vector<LocationNote> warnings;  // network_share | sync_folder
    bool ok() const { return problems.empty(); }
};
LocationCheck checkLocation(std::string_view parent, std::string_view folder, const LocationFacts& facts);
// MG-1315: the same rules for one path, shared with the notice on opening a song (midigenesis/core/song_location.h).
using mg::LocationRisk;
using mg::LocationRiskKind;
using mg::locationRisk;

// ---------------- providers ----------------
struct ProviderOption {
    std::string id, label, kind, model;
    bool remote = false;
    bool isDefault = false;  // the offline option only
};
std::vector<ProviderOption> providerOptions(const ai::ProviderProfileRegistry& reg);  // offline first
// Never substitutes another profile. Errors: composer.provider.missing (message from describeMissingProfile),
// composer.provider.reference (invalid reference).
Result<ai::ProviderProfile> resolveProvider(const ai::ProfileReference& ref, const ai::ProviderProfileRegistry& reg);
std::string providerChoiceText(const ai::ProfileReference& ref);
// Errors: composer.provider.json, composer.provider.schema, composer.provider.reference (profile.* message).
Result<ai::ProfileReference> parseProviderChoice(std::string_view text);

// ---------------- steps ----------------
enum class QuickStartStep { Brief, Provider, Location, Review };
enum class QuickStartState { Editing, Created, Cancelled };
std::string_view quickStartStepName(QuickStartStep s);  // brief | provider | location | review

class QuickStartFlow {
public:
    QuickStartStep step() const { return step_; }
    QuickStartState state() const { return state_; }
    // Validates the current step and moves on. Errors: composer.quickstart.state (not editing / already at review),
    // composer.brief.* (brief step: empty or invalid brief, title over 128 bytes or with control characters ->
    // composer.quickstart.title), composer.provider.* (provider step), composer.location.* (first problem).
    Status next(const QuickStartDraft& d, const ai::ProviderProfileRegistry& reg, const LocationFacts& facts);
    void back();
    bool canCreate() const { return state_ == QuickStartState::Editing && step_ == QuickStartStep::Review; }
    void cancel();   // no effect on anything stored; the host keeps the draft
    void created();  // the workspace and its drafts were stored
private:
    QuickStartStep step_ = QuickStartStep::Brief;
    QuickStartState state_ = QuickStartState::Editing;
};

// ---------------- new song drafts ----------------
// Stores every (key, text) pair in one checkpoint and returns it.
using DraftBundleSaver = std::function<Result<ws::CheckpointRecord>(const std::vector<std::pair<std::string, std::string>>&)>;
// composer.brief = canonical brief, composer.provider = provider choice text, in one checkpoint. Errors:
// composer.quickstart.save (the store refused), composer.brief.* (invalid brief).
Result<ws::CheckpointRecord> storeNewSongDrafts(const QuickStartDraft& d, const DraftBundleSaver& save);
// Workspace form: latest bundle of `branch` + both keys, one service checkpoint (reason manual) by the person.
Result<ws::CheckpointRecord> storeNewSongDrafts(ws::WorkspaceService& service, std::string_view branch, const QuickStartDraft& d);

// ---------------- MG-4128: the song's recorded provider, told when a song opens ----------------
// Contract: specs/4128-mg-4128-song-names-missing-provider/contracts/song-provider.md. Reads only the stored choice and
// the given profiles; contacts nothing and changes nothing. A message never repeats the stored text: an unreadable
// choice is named by its error code, and a readable one only by the fields of a valid reference.
enum class SongProviderState { None, SetUp, Missing, Recorded, Unreadable };
std::string_view songProviderStateName(SongProviderState s);  // none | set_up | missing | recorded | unreadable
struct SongProviderNotice {
    SongProviderState state = SongProviderState::None;
    std::optional<ai::ProfileReference> reference;  // a valid reference (set_up, missing, recorded)
    std::string code;     // the read error code (unreadable)
    std::string message;  // empty for none and set_up
    bool needsNotice() const { return state == SongProviderState::Missing || state == SongProviderState::Unreadable; }
};
// `stored`: the song's composer.provider draft, if any. `profiles`: this computer's provider profiles, or nullptr when the
// caller cannot read them (the command line): a recorded provider is then named as recorded.
SongProviderNotice songProviderNotice(const std::optional<std::string>& stored, const ai::ProviderProfileRegistry* profiles);
// The same for the latest drafts of `branch`, or of main when that branch has no recorded choice; drafts that cannot be read count
// as no choice.
SongProviderNotice songProviderNotice(ws::WorkspaceService& service, std::string_view branch, const ai::ProviderProfileRegistry* profiles);
// {"state","kind","origin","model","id","code","message"}; null for none.
Json songProviderNoticeJson(const SongProviderNotice& n);

}  // namespace mg::composer
