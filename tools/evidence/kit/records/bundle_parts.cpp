// MG-1506: see bundle_parts.h.
#include "bundle_parts.h"

#include "bundle.h"
#include "cli.h"
#include "record.h"
#include "refusals.h"
#include "zipstore.h"

#include <algorithm>
#include <optional>
#include <set>
#include <sstream>
#include <vector>

namespace mgevidence::kit::rec {

mg::Json finding(const std::string& path, const std::string& code, const std::string& detail) {
    mg::Json f = mg::Json::object();
    f["path"] = path;
    f["code"] = code;
    f["detail"] = detail;
    return f;
}

namespace {

constexpr const char* kBundle = "bundle.zip";
constexpr const char* kPartsList = "bundle.zip.parts.sha256";
constexpr const char* kBundleHash = "bundle.zip.sha256";
constexpr const char* kManifest = "bundle-manifest.json";
constexpr const char* kPartStart = "bundle.zip.part-";

// A file as a list describes it.
struct Recorded {
    std::string name, sha256;
    std::uint64_t bytes = 0;
};

struct PartsList {
    std::optional<Recorded> whole;  // only a line named bundle.zip
    std::vector<Recorded> parts;
};

std::vector<std::string> wordsOf(const std::string& line) {
    std::istringstream in(line);
    std::vector<std::string> words;
    for (std::string word; in >> word;) words.push_back(word);
    return words;
}

bool isNumber(const std::string& text) {
    return !text.empty() && text.size() <= 18 && std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; });
}

std::string partName(std::size_t index) { return kPartStart + std::string(index < 10 ? "0" : "") + std::to_string(index); }

// Reads `whole <hash> bundle.zip <n> bytes` and `part <hash> <name> <n> bytes`; a line `rejoin: ...` is for people. A line
// with a sealed name is counted and not looked at further.
PartsList readPartsList(const std::string& text, BundleCheck& check) {
    PartsList list;
    mg::Json& findings = check.findings;
    int wholeLines = 0;
    std::istringstream in(crlfToLf(text));
    int number = 0;
    for (std::string line; std::getline(in, line);) {
        ++number;
        const auto words = wordsOf(line);
        if (words.empty() || words[0] == "rejoin:") continue;
        if (hasSealedName(line)) {
            ++check.skipped;
            continue;
        }
        const std::string place = "line " + std::to_string(number);
        if (words.size() != 5 || (words[0] != "whole" && words[0] != "part") || words[1].size() != 64 || !isNumber(words[3]) ||
            words[4] != "bytes") {
            findings.push(finding(kPartsList, "bad_list", place + " cannot be read"));
            continue;
        }
        const Recorded row{words[2], words[1], std::stoull(words[3])};
        if (words[0] == "whole") {
            ++wholeLines;
            if (row.name == kBundle) list.whole = row;
            continue;
        }
        const std::string expected = partName(list.parts.size());
        if (row.name != expected) findings.push(finding(kPartsList, "bad_list", place + ": expected " + expected));
        list.parts.push_back(row);
    }
    if (wholeLines != 1 || !list.whole) findings.push(finding(kPartsList, "bad_list", "needs exactly one line for the whole bundle.zip"));
    if (list.parts.empty()) findings.push(finding(kPartsList, "bad_list", "has no line for a part"));
    return list;
}

// Compares the bytes of a file with what a list says about it. True when both agree.
bool compare(const std::string& bytes, const Recorded& recorded, mg::Json& findings) {
    if (bytes.size() != recorded.bytes) {
        findings.push(finding(recorded.name, "size_mismatch",
                              "list " + std::to_string(recorded.bytes) + ", file " + std::to_string(bytes.size())));
        return false;
    }
    const std::string hash = sha256(bytes);
    if (hash == recorded.sha256) return true;
    findings.push(finding(recorded.name, "sha256_mismatch", "list " + recorded.sha256 + ", file " + hash));
    return false;
}

// The bytes of all parts one after another, or nothing when a part is missing or wrong. `onDisk` holds the parts that are
// there; their place has been checked.
std::optional<std::string> joinParts(const fs::path& dir, const PartsList& list, const std::set<std::string>& onDisk, BundleCheck& check) {
    std::string joined;
    bool good = true;
    for (const auto& part : list.parts) {
        std::optional<std::string> bytes;
        if (onDisk.count(part.name)) bytes = readBytes(dir / pathFromUtf8(part.name));
        if (!bytes) {
            check.findings.push(finding(part.name, "missing", "in the parts list, not on disk"));
            good = false;
            continue;
        }
        ++check.partsChecked;
        if (!compare(*bytes, part, check.findings)) good = false;
        if (good) joined += *bytes;
    }
    if (!good) return std::nullopt;
    return joined;
}

// The files inside a bundle against its own list, and the two records that may lie beside it.
void checkInside(const std::string& bytes, const fs::path& dir, const std::set<std::string>& names, BundleCheck& check) {
    if (names.count(kBundleHash)) {
        std::string hash, size;
        std::istringstream in(crlfToLf(readBytes(dir / kBundleHash).value_or("")));
        for (std::string line; std::getline(in, line);) {
            const auto words = wordsOf(line);
            if (words.size() == 2 && words[0] == "sha256") hash = words[1];
            if (words.size() == 2 && words[0] == "bytes") size = words[1];
        }
        if (hash != sha256(bytes) || size != std::to_string(bytes.size()))
            check.findings.push(finding(kBundleHash, "record_mismatch", "hash or size is not that of the bundle"));
    }
    const BundleContent content = bundleVerifyBytes(bytes);
    if (!content.error.empty()) {
        check.findings.push(finding(kBundle, "bundle_unreadable", content.error));
        return;
    }
    check.skipped += content.skipped;
    check.filesInside = content.files;
    for (const auto& [path, reason] : content.mismatches)
        check.findings.push(finding(path, "bundle_mismatch", "inside the bundle: " + reason));
    if (names.count(kManifest) && readBytes(dir / kManifest) != content.manifest)
        check.findings.push(finding(kManifest, "record_mismatch", "differs from the list inside the bundle"));
}

}  // namespace

BundleCheck checkBundleFolder(const fs::path& dir) {
    BundleCheck check;
    std::set<std::string> names;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (hasSealedName(name)) ++check.skipped;
        else names.insert(name);
    }
    if (ec) throw EvidenceError(kExitIo, "evidence.io.list", "cannot list " + pathToUtf8(dir));

    // Only these files are opened below. Where each one really lies is checked first.
    const fs::path realDir = realPlace(dir, "the folder");
    std::set<std::string> partsOnDisk;
    for (const auto& name : names) {
        const bool isPart = name.rfind(kPartStart, 0) == 0;
        if (isPart) partsOnDisk.insert(name);
        if (isPart || name == kBundle || name == kPartsList || name == kBundleHash || name == kManifest)
            realPlace(dir / pathFromUtf8(name), name, realDir);
    }

    std::optional<std::string> joined;
    std::optional<Recorded> whole;
    if (names.count(kPartsList)) {
        const auto text = readBytes(dir / kPartsList);
        if (!text) throw EvidenceError(kExitIo, "evidence.io.read", std::string("cannot read ") + kPartsList);
        const PartsList list = readPartsList(*text, check);
        const bool goodList = check.findings.size() == 0;
        std::set<std::string> listed;
        for (const auto& part : list.parts) listed.insert(part.name);
        for (const auto& name : partsOnDisk)
            if (!listed.count(name)) check.findings.push(finding(name, "unlisted", "on disk, not in the parts list"));
        joined = joinParts(dir, list, partsOnDisk, check);
        whole = list.whole;
        const bool sameBytes = joined && whole && compare(*joined, *whole, check.findings);
        if (!goodList || !sameBytes) joined.reset();
    } else if (!partsOnDisk.empty()) {
        check.findings.push(finding(kPartsList, "no_list", std::to_string(partsOnDisk.size()) + " parts without a parts list"));
    } else if (!names.count(kBundle)) {
        check.findings.push(finding(kBundle, "no_list", "neither the bundle nor parts of it are here"));
    }

    if (names.count(kBundle)) {
        const auto bytes = readBytes(dir / kBundle);
        if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", std::string("cannot read ") + kBundle);
        if (whole) compare(*bytes, *whole, check.findings);
        checkInside(*bytes, dir, names, check);
    } else if (joined) {
        checkInside(*joined, dir, names, check);
    }
    return check;
}

}  // namespace mgevidence::kit::rec
