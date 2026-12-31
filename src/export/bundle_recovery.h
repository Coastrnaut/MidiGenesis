// Interrupted replace of a song bundle (MG-1041 amendment 001). Private to src/export; the public entry point is
// recoverInterruptedBundle in midigenesis/export/package.h.
//
// A replace makes two folder moves: "song" -> "song.previous-T", then "song.partial-T" -> "song". When the program or the
// computer stops between them, "song" is missing and the old bundle sits in "song.previous-T". The functions here find
// that state and put the old bundle back by one rename. They never delete or change a folder in any other way.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"
#include "midigenesis/export/package.h"

namespace mg::exporter::detail {

// Where a bundle goes: a folder `safe` directly inside `parent`.
struct BundleTarget {
    std::filesystem::path parent;
    std::string safe;
    std::filesystem::path folder;  // parent / safe
};
// Checks the requested name and the parent. Codes: bundle.unsafe_name, bundle.no_parent.
Result<BundleTarget> bundleTarget(const std::string& parentDir, const std::string& name);

ExistingBundle existingBundle(const std::filesystem::path& folder);
// The refusal for ExistingBundle::Other.
Error notABundleError(const BundleTarget& target);

// MG-4876: what is in a bundle folder besides its manifest, the files the manifest names and the files the system makes
// (".DS_Store", "Thumbs.db", "desktop.ini", and MG-5346: a Mac's hidden "._NAME" beside one of the bundle's files NAME), by its
// place in the folder, sorted. Links are not followed.
std::vector<std::string> otherFiles(const std::filesystem::path& folder);
Error otherFilesError(const BundleTarget& target, const std::vector<std::string>& files);

// The lock every replace in one parent folder holds over its two moves. Its holder may move bundles there; nobody else
// may decide that a replace was interrupted. The system releases it when its holder ends.
std::string swapLockName(const std::filesystem::path& parent);
// Tries until the lock is free or waitMs has passed.
bool acquireWithin(platform::NamedProcessLock& lock, int waitMs);
Error busyError(const BundleTarget& target);

// Only while holding the lock. Puts the old bundle back when the target is missing and exactly one complete previous
// bundle is there. Codes: bundle.interrupted (several, or an incomplete one), bundle.io, bundle.swap.
Result<BundleRecovery> putBackPreviousBundle(const BundleTarget& target);

// The sentence about a put-back bundle, for an export that left it there or for one that then replaced it.
std::string putBackNote(const BundleTarget& target, const std::string& unfinishedCopy, bool thenReplaced);

// One sentence naming the previous folders still beside an existing bundle, without the folder `except`; empty when
// there is none.
std::string keptCopiesNote(const BundleTarget& target, const std::string& except);

}  // namespace mg::exporter::detail
