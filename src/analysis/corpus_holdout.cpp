// MG-913: holdout seal verification of scripts/experiments/corpus.py (MG-776, R6-235), read-only. Reads
// tests/fixtures/r6/holdout (sealed.sha256, the unsealed files, unseal.json), the given evidence-build record and, once
// unseal.json exists, three read-only git queries through GitQuery. Never the sealed holdout folder or its backup.
#include <algorithm>
#include <set>

#include "corpus_util.h"
#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/simple_id.h"

namespace mg::analysis::corpus {

using namespace detail;

namespace {

const std::string kHashes = std::string(kHoldoutDir) + "/sealed.sha256";
const std::string kUnseal = std::string(kHoldoutDir) + "/unseal.json";

using Entries = std::vector<std::pair<std::string, std::string>>;  // (sha256, path)

// MG-1032: `<64 lower hex>  <briefs|sidecars|songs>/<name>`, name of [A-Za-z0-9._-]+ and not "." or ".." (was a regex).
bool parseHashLine(const std::string& line, std::string* sha, std::string* path) {
    if (line.size() < 66 || !mg::ids::isLowerHex(std::string_view(line).substr(0, 64), 64) || line.compare(64, 2, "  ") != 0) return false;
    const std::string rel = line.substr(66);
    const auto slash = rel.find('/');
    if (slash == std::string::npos) return false;
    const std::string folder = rel.substr(0, slash), name = rel.substr(slash + 1);
    if (folder != "briefs" && folder != "sidecars" && folder != "songs") return false;
    if (name.empty() || name == "." || name == "..") return false;
    for (const char c : name)
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')) return false;
    *sha = line.substr(0, 64);
    *path = rel;
    return true;
}

// `set <64 lower hex>`.
bool parseSetLine(const std::string& line, std::string* sha) {
    if (line.size() != 68 || line.compare(0, 4, "set ") != 0 || !mg::ids::isLowerHex(std::string_view(line).substr(4), 64)) return false;
    *sha = line.substr(4);
    return true;
}

std::pair<Entries, std::string> holdoutHashes(const fs::path& root) {
    const fs::path p = (root / kHashes).lexically_normal();
    guardPath(p);
    std::string text;
    {
        auto t = readText(utf8Of(p));
        if (!t.ok()) fail("corpus.io", "cannot read " + kHashes + ": " + (t.error().code == "io.not_found" ? "FileNotFoundError" : "OSError"));
        text = t.value();
    }
    std::vector<std::string> lines;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= text.size(); ++i)
        if (i == text.size() || text[i] == '\n') {
            lines.push_back(text.substr(start, i - start));
            start = i + 1;
        }
    const std::string malformed = kHashes + " malformed: expected '<sha256>  <path>' lines and a final 'set <sha256>'";
    std::string setHash;
    if (text.find('\r') != std::string::npos || lines.size() < 3 || !lines.back().empty() || !parseSetLine(lines[lines.size() - 2], &setHash))
        fail("corpus.holdout_record", malformed);
    Entries entries;
    std::string body;
    for (std::size_t n = 0; n + 2 < lines.size(); ++n) {
        std::string sha, path;
        if (!parseHashLine(lines[n], &sha, &path)) fail("corpus.holdout_record", kHashes + " line " + std::to_string(n + 1) + " malformed");
        entries.push_back({sha, path});
        body += (n ? "\n" : "") + lines[n];
    }
    std::vector<std::string> paths;
    for (const auto& e : entries) paths.push_back(e.second);
    std::vector<std::string> sortedUnique = paths;
    std::sort(sortedUnique.begin(), sortedUnique.end());
    sortedUnique.erase(std::unique(sortedUnique.begin(), sortedUnique.end()), sortedUnique.end());
    if (paths != sortedUnique) fail("corpus.holdout_record", kHashes + " paths not sorted or duplicated");
    if (sha256Hex(body) != setHash) fail("corpus.holdout_record", kHashes + " set hash does not recompute");
    return {entries, setHash};
}

void compare(const fs::path& folder, const Entries& entries, std::vector<std::string>& missing, std::vector<std::string>& mismatched) {
    for (const auto& [sha, rel] : entries) {
        const fs::path p = (folder / pathOf(rel)).lexically_normal();
        guardPath(p);
        std::error_code ec;
        if (!fs::is_regular_file(p, ec)) missing.push_back(rel);
        else if (sha256Of(p) != sha) mismatched.push_back(rel);
    }
}

std::vector<std::string> extraFiles(const fs::path& root, const Entries& entries) {
    std::set<std::string> allowed = {kHashes, kUnseal};
    for (const auto& e : entries) allowed.insert(std::string(kHoldoutDir) + "/" + e.second);
    const fs::path folder = (root / kHoldoutDir).lexically_normal();
    guardPath(folder);
    std::vector<std::string> found;
    std::error_code ec;
    if (fs::is_directory(folder, ec))
        for (fs::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file(ec)) found.push_back(relOf(root, it->path()));
    std::sort(found.begin(), found.end());
    std::vector<std::string> out;
    for (const auto& f : found)
        if (!allowed.count(f)) out.push_back(f);
    return out;
}

Json evidenceSourceCommit(const fs::path& p) {
    auto t = readText(utf8Of(p));
    if (!t.ok()) return Json();
    auto j = Json::parse(t.value());
    if (!j.ok() || !j.value().isObject() || !truthy(j.value()["source_commit"])) return Json();
    return j.value()["source_commit"];
}

Json summary(const std::string& outcome, const Entries& entries, const std::string& setHash, std::vector<std::string> problems = {}) {
    std::sort(problems.begin(), problems.end());
    Json doc = Json::object();
    doc["schema"] = "midigenesis.r6.holdout_check.v1";
    doc["outcome"] = outcome;
    doc["files"] = Json(static_cast<std::int64_t>(entries.size()));
    doc["set_sha256"] = setHash;
    Json pr = Json::array();
    for (const auto& p : problems) pr.push(p);
    doc["problems"] = pr;
    if (outcome == "holdout_hash_mismatch" || outcome == "holdout_files_missing") doc["not_estimable"] = outcome;
    return doc;
}

}  // namespace

Result<Json> holdoutVerify(const std::string& rootText, const std::string& evidenceBuildPath, GitQuery& git) {
    try {
        const fs::path root = absoluteOf(rootText);
        guardPath(root);
        if (evidenceBuildPath.empty()) fail("corpus.source", "the evidence-build record was not given");
        const fs::path evidenceBuild = absoluteOf(evidenceBuildPath);
        guardPath(evidenceBuild);
        const auto [entries, setHash] = holdoutHashes(root);
        const auto extra = extraFiles(root, entries);
        std::error_code ec;
        const fs::path unsealPath = (root / kUnseal).lexically_normal();
        if (!fs::is_regular_file(unsealPath, ec)) {
            std::vector<std::string> listed;
            for (const auto& f : extraFiles(root, {}))
                if (f != kHashes) listed.push_back(f);
            return summary(listed.empty() ? "sealed" : "holdout_files_unexpected", entries, setHash, listed);
        }
        Json record;
        {
            auto t = readText(utf8Of(unsealPath));
            auto j = t.ok() ? Json::parse(t.value()) : Result<Json>::fail("io", "");
            if (!j.ok() || !j.value().isObject() || !(j.value()["schema"].isString() && j.value()["schema"].asString() == "midigenesis.r6.holdout_unseal.v1"))
                fail("corpus.holdout_record", kUnseal + " malformed");
            record = j.value();
        }
        std::vector<std::string> missing, mismatched;
        compare((root / kHoldoutDir).lexically_normal(), entries, missing, mismatched);
        if (!missing.empty()) return summary("holdout_files_missing", entries, setHash, missing);
        if (!mismatched.empty() || !pyEqual(record["set_sha256"], Json(setHash)))
            return summary("holdout_hash_mismatch", entries, setHash, mismatched.empty() ? std::vector<std::string>{"set_sha256 in unseal.json"} : mismatched);
        if (!extra.empty()) return summary("holdout_files_unexpected", entries, setHash, extra);
        const Json source = evidenceSourceCommit(evidenceBuild);
        if (source.isNull() || !pyEqual(record["evidence_source_commit"], source))
            return summary("unseal_not_after_freeze", entries, setHash, {"evidence_source_commit differs from the evidence-build record"});
        auto added = git.addedCommits(kUnseal);
        if (!added.ok()) fail("corpus.io", added.error().message);
        bool dirty = false;
        if (!added.value().empty()) {
            auto st = git.statusPorcelain(kUnseal);
            if (!st.ok()) fail("corpus.io", st.error().message);
            dirty = !strip(st.value()).empty();
        }
        if (added.value().empty() || dirty) return summary("unseal_not_committed", entries, setHash, {kUnseal});
        const std::string unsealCommit = added.value().front();
        const std::string src = pyStr(source);
        bool after = false;
        if (unsealCommit != src) {
            auto anc = git.isAncestor(src, unsealCommit);
            if (!anc.ok()) fail("corpus.io", anc.error().message);
            after = anc.value();
        }
        if (!after)
            return summary("unseal_not_after_freeze", entries, setHash,
                           {"unseal commit " + unsealCommit.substr(0, 10) + " does not descend from " + src.substr(0, 10)});
        Json doc = summary("verified", entries, setHash);
        doc["unseal_commit"] = unsealCommit;
        doc["evidence_source_commit"] = source;
        doc["excluded"] = record.contains("excluded") ? record["excluded"] : Json::array();
        return doc;
    } catch (const CorpusError& e) {
        return Result<Json>::fail(e.code, e.what());
    }
}

}  // namespace mg::analysis::corpus
