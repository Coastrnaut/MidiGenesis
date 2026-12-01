#pragma once
// Studio 2.0 global project header (MG-397). Qt-free, network-free (mg_core).
// Contract: specs/397-mg-397-global-project-header/contracts/header-contract.md.
//
// The header derives text for the song, branch (accepted or draft), revision, save state, draft checkpoints and
// provider status from the existing authorities - the MG-337 save tracker view, the MG-343 checkpoint view, the
// document's revision token, the MG-484 routing table and the MG-483 profile registry. It stores nothing and owns
// nothing. Invariant: HeaderSave::Saved is produced only from the tracker's Saved state and always names a committed
// revision; an uncommitted state never gets a number (the last committed head is named as the safe revision instead).
// Header text never contains an endpoint origin, key, e-mail address or file path (provider kind and label only).
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/durability.h"

namespace mg::ai {
class ProviderProfileRegistry;
}
namespace mg::orch {
class RoutingTable;
}

namespace mg::shell {

inline constexpr std::size_t kHeaderElideChars = 40;

enum class HeaderSave : std::uint8_t { NoChanges, NotSaved, Saving, Saved, SaveFailed, ReadOnly, SavedToFile };
// "No changes", "Not saved", "Saving...", "Saved", "Save failed", "Read-only", "Saved to file" (MG-310 glossary).
std::string_view headerSaveLabel(HeaderSave s);
std::string_view headerSaveId(HeaderSave s);  // no_changes | not_saved | saving | saved | save_failed | read_only | saved_to_file

enum class StorageMode : std::uint8_t { Legacy, Attached, ReadOnly };

enum class ProviderBadge : std::uint8_t { Offline, Claude, LocalModel, Other, Unknown };
std::string_view providerBadgeLabel(ProviderBadge b);  // Offline | Claude | Local model | Other provider | Unknown provider

struct HeaderProvider {
    ProviderBadge badge = ProviderBadge::Offline;
    std::string label;       // badge label, plus the profile's own label when it has one (no origin)
    std::size_t routes = 0;  // default / role / task routes using it
};
// Distinct non-offline routing targets (default, roles, task overrides) grouped per profile, sorted by badge then label.
// Empty when everything routes offline. Never contacts anything.
std::vector<HeaderProvider> providerBadges(const orch::RoutingTable& routing, const ai::ProviderProfileRegistry& profiles);
// Adds `p` (e.g. the provider selected in the Models panel); an entry with the same badge and label gains its routes.
void mergeProvider(std::vector<HeaderProvider>& list, HeaderProvider p);
// True for http(s) URLs or origins whose host is localhost, 127.0.0.1 or [::1].
bool isLoopbackEndpoint(std::string_view url);

struct HeaderInput {
    std::string songTitle;
    std::string branch = "main";
    bool branchIsMain = true;
    StorageMode mode = StorageMode::Legacy;
    std::string revisionToken;  // "w1-<seq>-<hash>" (attached / read-only) or "legacy-<n>"
    ws::SaveView save;          // attached only
    bool legacyDirty = false;
    bool legacyHasPath = false;
    std::optional<ws::CheckpointView> checkpoint;  // attached writable only
    std::vector<HeaderProvider> providers;
    std::size_t runningProviderJobs = 0;  // provider-backed jobs queued or running now (actual count)
};

struct HeaderElement {
    std::string text;            // shown (song and branch elided at kHeaderElideChars)
    std::string tooltip;         // complete details
    std::string accessibleName;  // complete, spoken
};

struct HeaderView {
    HeaderSave save = HeaderSave::NoChanges;
    std::optional<std::uint64_t> savedRevision;  // Saved only
    std::optional<std::uint64_t> safeRevision;   // last committed head when not Saved
    bool retryOffered = false;                   // SaveFailed only
    bool draft = false;                          // branch is not main
    HeaderElement song, branch, revision, saveState, drafts, providers;
};

HeaderView buildProjectHeader(const HeaderInput& in);

// The sequence of a "w1-<seq>-<hash>" token, empty for legacy or malformed tokens.
std::optional<std::uint64_t> committedSequence(std::string_view revisionToken);
// Elides `text` to at most `max` characters (UTF-8 code points), ending in "..." when shortened.
std::string elide(std::string_view text, std::size_t max = kHeaderElideChars);

}  // namespace mg::shell
