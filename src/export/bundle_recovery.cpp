// Interrupted replace of a song bundle (MG-1041 amendment 001); see bundle_recovery.h.
#include "bundle_recovery.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <set>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace fs = std::filesystem;

namespace {

// A ".." segment between separators or at either end of the requested name (FR-005).
bool hasDotDotSegment(const std::string& name) {
    std::size_t start = 0;
    while (true) {
        const std::size_t sep = name.find_first_of("/\\", start);
        if (name.substr(start, sep == std::string::npos ? std::string::npos : sep - start) == "..") return true;
        if (sep == std::string::npos) return false;
        start = sep + 1;
    }
}

// The token form of helperToken() in package.cpp: three groups of lower-case hex digits joined by '-', no group
// starting with 0. The second group counts nanoseconds and has at least 8 digits, so a date a person types never fits.
bool isHelperToken(const std::string& token) {
    const std::size_t first = token.find('-');
    if (first == std::string::npos) return false;
    const std::size_t second = token.find('-', first + 1);
    if (second == std::string::npos) return false;
    const std::string groups[] = {token.substr(0, first), token.substr(first + 1, second - first - 1), token.substr(second + 1)};
    for (const std::string& group : groups) {
        if (group.empty() || group.front() == '0') return false;
        for (const char c : group)
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return groups[1].size() >= 8;
}

// The token after the last ".previous-" of a file name, or empty. Reads the native characters, so any name is safe.
std::string previousToken(const fs::path& fileName) {
    const fs::path::string_type& name = fileName.native();
    const fs::path::string_type mark = fs::path(".previous-").native();
    const std::size_t at = name.rfind(mark);
    if (at == fs::path::string_type::npos) return {};
    std::string token;
    for (std::size_t i = at + mark.size(); i < name.size(); ++i) {
        const auto c = name[i];
        if (c < '-' || c > 'f') return {};  // outside the token's characters; isHelperToken checks the rest
        token.push_back(static_cast<char>(c));
    }
    return isHelperToken(token) ? token : std::string();
}

std::string previousName(const std::string& safe, const std::string& token) { return safe + ".previous-" + token; }

bool isRealFolder(const fs::path& p) {
    std::error_code ec;
    return fs::symlink_status(p, ec).type() == fs::file_type::directory;
}

// True unless the system says clearly that nothing has this name.
bool somethingAt(const fs::path& p) {
    std::error_code ec;
    return fs::symlink_status(p, ec).type() != fs::file_type::not_found;
}

// Tokens of the previous folders of this target, sorted. Links are not followed.
Result<std::vector<std::string>> previousTokens(const detail::BundleTarget& target) {
    std::vector<std::string> tokens;
    std::error_code ec;
    fs::directory_iterator it(target.parent, ec);
    for (; !ec && it != fs::directory_iterator(); it.increment(ec)) {
        const std::string token = previousToken(it->path().filename());
        if (token.empty()) continue;
        // The file system compares the names, so upper and lower case follow the rule of the volume.
        std::error_code same;
        const fs::path expected = target.parent / pathFromUtf8(previousName(target.safe, token));
        if (isRealFolder(it->path()) && fs::equivalent(expected, it->path(), same) && !same) tokens.push_back(token);
    }
    if (ec) return Result<std::vector<std::string>>::fail("bundle.io", "cannot list the folder of the bundle");
    std::sort(tokens.begin(), tokens.end());
    return tokens;
}

// The manifest of a folder this exporter wrote, or null.
Json bundleManifest(const fs::path& folder) {
    auto bytes = midi::readFileBytes(pathToUtf8(folder / "manifest.json"));
    if (!bytes) return {};
    auto manifest = Json::parse(std::string(bytes.value().begin(), bytes.value().end()));
    if (!manifest || !manifest.value().isObject()) return {};
    if (manifest.value()["schema"].asString() != "midigenesis.bundle") return {};
    return manifest.value();
}

// Every file the bundle's manifest lists is there. A file the person edited or added does not matter: putting the
// bundle back only renames its folder.
bool isCompleteBundle(const fs::path& folder) {
    const Json manifest = bundleManifest(folder);
    if (!manifest.isObject()) return false;
    const Json& files = manifest["files"];
    if (!files.isObject() || files.size() == 0) return false;
    for (const auto& [name, hash] : files.asObject()) {
        std::error_code ec;
        if (fs::symlink_status(folder / pathFromUtf8(name), ec).type() != fs::file_type::regular) return false;
    }
    return true;
}

std::string joinedNames(const std::string& safe, const std::vector<std::string>& tokens) {
    std::string names;
    for (const std::string& token : tokens) names += (names.empty() ? "'" : ", '") + previousName(safe, token) + "'";
    return names;
}

std::string joinedFiles(const std::vector<std::string>& files) {
    constexpr std::size_t kNamed = 10;
    std::string names;
    for (std::size_t i = 0; i < std::min(files.size(), kNamed); ++i) names += (i ? ", '" : "'") + files[i] + "'";
    if (files.size() > kNamed) names += " and " + std::to_string(files.size() - kNamed) + " more";
    return names;
}

}  // namespace

namespace detail {

Result<BundleTarget> bundleTarget(const std::string& parentDir, const std::string& name) {
    using R = Result<BundleTarget>;
    if (hasDotDotSegment(name)) return R::fail("bundle.unsafe_name", "the bundle name '" + name + "' has a '..' segment (refused, nothing written)");
    BundleTarget target;
    target.safe = safeFileName(name);
    target.parent = pathFromUtf8(parentDir);
    // "out/" and "out" are the same folder; the direct-child check below compares the paths.
    if (!target.parent.has_filename() && target.parent.has_relative_path()) target.parent = target.parent.parent_path();
    std::error_code ec;
    if (!fs::is_directory(target.parent, ec)) return R::fail("bundle.no_parent", "parent directory does not exist");
    target.folder = target.parent / pathFromUtf8(target.safe);
    if (target.folder.parent_path() != target.parent || target.folder.filename() != pathFromUtf8(target.safe))
        return R::fail("bundle.unsafe_name", "the bundle name '" + name + "' does not give a folder directly inside the parent");
    return target;
}

ExistingBundle existingBundle(const fs::path& folder) {
    if (!somethingAt(folder)) return ExistingBundle::None;
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return ExistingBundle::Other;
    const fs::directory_iterator first(folder, ec);
    if (ec) return ExistingBundle::Other;
    if (first == fs::directory_iterator()) return ExistingBundle::EmptyFolder;
    return bundleManifest(folder).isObject() ? ExistingBundle::Bundle : ExistingBundle::Other;
}

Error notABundleError(const BundleTarget& target) {
    return Error{"bundle.exists", "'" + target.safe + "' already exists and is not a MidiGenesis bundle; it was not changed and is never replaced, so choose another folder or name"};
}

// MG-5346: "DIR/._NAME", which macOS writes beside "DIR/NAME" on a volume without its file rights. Only for a file of the bundle, and
// only with the mark at its start (AppleDouble, RFC 1740): a person's file of that name stays theirs, also when it can't be read.
static bool isMacFileOf(const std::set<std::string>& ownFiles, const fs::path& entry, const std::string& name) {
    const std::size_t last = name.rfind('/') + 1;  // 0 without a folder
    if (name.compare(last, 2, "._") != 0 || !ownFiles.contains(name.substr(0, last) + name.substr(last + 2))) return false;
    std::error_code ec;
    if (fs::symlink_status(entry, ec).type() != fs::file_type::regular) return false;
    std::ifstream in(entry, std::ios::binary);
    char start[4] = {};
    return in.read(start, 4) && std::string_view(start, 4) == std::string_view("\x00\x05\x16\x07", 4);
}

std::vector<std::string> otherFiles(const fs::path& folder) {
    std::set<std::string> ours = {"manifest.json", "tracks", "variations"};
    std::set<std::string> ownFiles = {"manifest.json"};
    const Json manifest = bundleManifest(folder);
    if (manifest.isObject() && manifest["files"].isObject())
        for (const auto& [name, hash] : manifest["files"].asObject()) {
            ours.insert(name);
            ownFiles.insert(name);
            for (auto cut = name.rfind('/'); cut != std::string::npos && cut > 0; cut = name.rfind('/', cut - 1)) ours.insert(name.substr(0, cut));
        }
    std::vector<std::string> others;
    std::vector<fs::path> open = {folder};
    while (!open.empty()) {
        const fs::path at = open.back();
        open.pop_back();
        std::error_code ec;
        fs::directory_iterator it(at, ec);
        for (; !ec && it != fs::directory_iterator(); it.increment(ec)) {
            const fs::path& entry = it->path();
            const std::string name = pathToGenericUtf8(entry.lexically_relative(folder));
            const std::string last = pathToUtf8(entry.filename());
            const bool isFolder = isRealFolder(entry);
            if (isFolder && ours.contains(name)) open.push_back(entry);
            else if (!ours.contains(name) && !isMacFileOf(ownFiles, entry, name) && (isFolder || (last != ".DS_Store" && last != "Thumbs.db" && last != "desktop.ini")))
                others.push_back(name);
        }
        if (ec) others.push_back(at == folder ? "." : pathToGenericUtf8(at.lexically_relative(folder)));  // not readable: what it holds is not known
    }
    std::sort(others.begin(), others.end());
    return others;
}

Error otherFilesError(const BundleTarget& target, const std::vector<std::string>& files) {
    return Error{"bundle.other_files", "'" + target.safe + "' also holds files that the export did not make: " + joinedFiles(files) +
                                           "; nothing was changed. Move them out of that folder, or choose another folder or name"};
}

std::string swapLockName(const fs::path& parent) {
    std::error_code ec;
    fs::path folder = fs::canonical(parent, ec);
    if (ec) folder = fs::absolute(parent, ec);
    // The lock belongs to one user (on POSIX its file cannot be opened by another), so the user is part of the name.
    const auto user = platform::getEnv(platform::kWindows ? "USERNAME" : "USER");
    return "bundle-" + sha256Hex(pathToGenericUtf8(folder) + "\n" + user.value_or("")).substr(0, 32);
}

bool acquireWithin(platform::NamedProcessLock& lock, int waitMs) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
    while (!lock.acquire(false)) {
        if (std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return true;
}

Error busyError(const BundleTarget& target) {
    return Error{"bundle.busy", "another export is replacing a bundle in the folder of '" + target.safe + "'; this export wrote nothing, export again when it has finished"};
}

Result<BundleRecovery> putBackPreviousBundle(const BundleTarget& target) {
    using R = Result<BundleRecovery>;
    BundleRecovery out;
    if (somethingAt(target.folder)) return out;
    const auto tokens = previousTokens(target);
    if (!tokens) return tokens.error();
    if (tokens.value().empty()) return out;
    const bool several = tokens.value().size() > 1;
    const std::string previous = previousName(target.safe, tokens.value().front());
    const fs::path folder = target.parent / pathFromUtf8(previous);
    if (several || !isCompleteBundle(folder))
        return R::fail("bundle.interrupted", "an earlier export of '" + target.safe + "' was interrupted and " +
                                                 (several ? "several earlier copies were kept: " : "its kept copy is incomplete: ") + joinedNames(target.safe, tokens.value()) +
                                                 "; nothing was changed. Rename the copy you want to keep to '" + target.safe + "' or move these folders away, then export again");
    if (!platform::renameFolder(folder, target.folder)) {  // waits for a file in it that another program has open for a moment (MG-5245)
        if (somethingAt(target.folder)) return out;  // an exporter this lock does not reach finished its replace
        return R::fail("bundle.swap", "an earlier export of '" + target.safe + "' was interrupted; its previous bundle is in '" + previous + "' and could not be put back");
    }
    out.restored = true;
    const std::string partial = target.safe + ".partial-" + tokens.value().front();
    if (isRealFolder(target.parent / pathFromUtf8(partial))) out.unfinishedCopy = partial;
    out.note = putBackNote(target, out.unfinishedCopy, false);
    return out;
}

std::string putBackNote(const BundleTarget& target, const std::string& unfinishedCopy, bool thenReplaced) {
    std::string note = "a copy of '" + target.safe + "' left by an earlier export was put back";
    if (thenReplaced) note += " and then replaced";
    if (!unfinishedCopy.empty()) note += " (the unfinished new copy is in '" + unfinishedCopy + "')";
    return note;
}

std::string keptCopiesNote(const BundleTarget& target, const std::string& except) {
    const auto listed = previousTokens(target);
    if (!listed) return {};
    std::vector<std::string> tokens;
    for (const std::string& token : listed.value())
        if (previousName(target.safe, token) != except) tokens.push_back(token);
    if (tokens.empty()) return {};
    return "an older copy of this bundle was kept: " + joinedNames(target.safe, tokens) + "; delete it when you no longer need it";
}

}  // namespace detail

ExistingBundle existingBundle(const std::string& parentDir, const std::string& name) {
    const auto target = detail::bundleTarget(parentDir, name);
    return target ? detail::existingBundle(target.value().folder) : ExistingBundle::None;
}

std::string otherFilesInBundle(const std::string& parentDir, const std::string& name) {
    const auto target = detail::bundleTarget(parentDir, name);
    if (!target || detail::existingBundle(target.value().folder) != ExistingBundle::Bundle) return {};
    return joinedFiles(detail::otherFiles(target.value().folder));
}

std::string keptBundleCopies(const std::string& parentDir, const std::string& name) {
    const auto target = detail::bundleTarget(parentDir, name);
    if (!target) return {};
    const auto tokens = previousTokens(target.value());
    return tokens ? joinedNames(target.value().safe, tokens.value()) : std::string();
}

Result<BundleRecovery> recoverInterruptedBundle(const std::string& parentDir, const std::string& name, int waitMs) {
    const auto target = detail::bundleTarget(parentDir, name);
    if (!target) return target.error();
    // Nearly always there is nothing to do; then no lock is taken.
    if (somethingAt(target.value().folder)) return BundleRecovery{};
    const auto tokens = previousTokens(target.value());
    if (!tokens) return tokens.error();
    if (tokens.value().empty()) return BundleRecovery{};
    // Maybe interrupted, maybe a replace that is still running: only the holder of the lock can tell.
    platform::NamedProcessLock lock(detail::swapLockName(target.value().parent));
    if (!detail::acquireWithin(lock, waitMs)) return detail::busyError(target.value());
    return detail::putBackPreviousBundle(target.value());
}

}  // namespace mg::exporter
