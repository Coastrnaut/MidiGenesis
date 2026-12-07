// `mg_evidence equiv export --old-rev REV --out DIR [--path P]...` (MG-907, research D3): scripts/experiments (or the
// named subpaths) at a revision, byte for byte from git objects (no checkout, no line-end or filter conversion), plus
// DIR/export-manifest.json {schema mg.evidence.export/1, rev, paths, files [{path, size, sha256}]} sorted by path.
// B2: every migration's old entry test loads the pre-migration analysis from this export.
#include "equiv.h"

#include "canonjson.h"
#include "cli.h"
#include "proc.h"

#include <map>

namespace mgevidence {

namespace {

constexpr const char* kExperiments = "scripts/experiments";

void checkExportPath(const std::string& p) {
    const std::string base = kExperiments;
    bool inside = p == base || (p.size() > base.size() && p.compare(0, base.size() + 1, base + "/") == 0);
    if (inside && (p.find('\\') != std::string::npos || p.find("/../") != std::string::npos ||
                   (p.size() >= 3 && p.compare(p.size() - 3, 3, "/..") == 0) || p.find("/./") != std::string::npos))
        inside = false;
    if (!inside)
        throw EvidenceError(kExitRefused, "evidence.refused.outside_experiments",
                            "--path " + p + " is not scripts/experiments or a path below it");
}

}  // namespace

bool folderNonEmpty(const fs::path& dir) {
    std::error_code ec;
    if (!fs::exists(dir, ec)) return false;
    if (!fs::is_directory(dir, ec)) return true;
    return fs::directory_iterator(dir, ec) != fs::directory_iterator();
}

std::string resolveCommit(const fs::path& root, const std::string& rev) {
    const auto r = runGit(root, {"rev-parse", "--verify", "--quiet", rev + "^{commit}"});
    std::string sha = r.out;
    while (!sha.empty() && (sha.back() == '\n' || sha.back() == '\r')) sha.pop_back();
    if (r.rc != 0 || sha.size() != 40)
        throw EvidenceError(kExitValidation, "evidence.validation.unknown_revision", "unknown revision " + rev);
    return sha;
}

mg::Json exportTree(const fs::path& root, const std::string& rev, std::vector<std::string> paths, const fs::path& out) {
    if (paths.empty()) paths.push_back(kExperiments);
    for (const auto& p : paths) checkExportPath(p);
    if (folderNonEmpty(out))
        throw EvidenceError(kExitRefused, "evidence.refused.not_empty", "--out " + pathToUtf8(out) + " is not empty");
    const std::string commit = resolveCommit(root, rev);

    std::vector<std::string> args = {"ls-tree", "-r", "-z", "--full-tree", commit, "--"};
    args.insert(args.end(), paths.begin(), paths.end());
    const auto ls = runGit(root, args);
    if (ls.rc != 0) throw EvidenceError(kExitInternal, "evidence.internal.git", "git ls-tree failed for " + commit);
    std::map<std::string, std::string> blobs;  // path -> sha
    std::size_t start = 0;
    while (start < ls.out.size()) {
        std::size_t end = ls.out.find('\0', start);
        if (end == std::string::npos) end = ls.out.size();
        const std::string rec = ls.out.substr(start, end - start);
        start = end + 1;
        if (rec.empty()) continue;
        const std::size_t tab = rec.find('\t');
        const std::string head = rec.substr(0, tab), path = rec.substr(tab + 1);
        const std::string mode = head.substr(0, head.find(' '));
        if (mode == "120000" || mode == "160000")
            throw EvidenceError(kExitValidation, "evidence.validation.unsupported_entry",
                                path + " is a " + (mode == "120000" ? "symlink" : "submodule") + " (not exported)");
        blobs[path] = head.substr(head.rfind(' ') + 1);
    }
    std::string batchIn;
    for (const auto& [path, sha] : blobs) batchIn += sha + "\n";
    std::map<std::string, std::string> content;  // sha -> bytes
    if (!blobs.empty()) {
        const auto cat = runGit(root, {"cat-file", "--batch"}, batchIn);
        if (cat.rc != 0) throw EvidenceError(kExitInternal, "evidence.internal.git", "git cat-file --batch failed");
        std::size_t pos = 0;
        while (pos < cat.out.size()) {
            const std::size_t nl = cat.out.find('\n', pos);
            if (nl == std::string::npos) break;
            const std::string header = cat.out.substr(pos, nl - pos);  // <sha> <type> <size>
            const std::size_t s1 = header.find(' '), s2 = header.rfind(' ');
            if (s1 == std::string::npos || s2 == s1)
                throw EvidenceError(kExitInternal, "evidence.internal.git", "unexpected cat-file output: " + header);
            const std::size_t size = static_cast<std::size_t>(std::stoull(header.substr(s2 + 1)));
            content[header.substr(0, s1)] = cat.out.substr(nl + 1, size);
            pos = nl + 1 + size + 1;  // content then LF
        }
    }
    std::error_code ec;
    fs::create_directories(out, ec);
    mg::JsonArray files;
    for (const auto& [path, sha] : blobs) {
        const auto it = content.find(sha);
        if (it == content.end()) throw EvidenceError(kExitInternal, "evidence.internal.git", "missing blob for " + path);
        const fs::path target = out / pathFromUtf8(path);
        fs::create_directories(target.parent_path(), ec);
        if (!writeBytes(target, it->second))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + path);
        mg::JsonObject f;
        f["path"] = path;
        f["size"] = static_cast<std::int64_t>(it->second.size());
        f["sha256"] = sha256(it->second);
        files.emplace_back(std::move(f));
    }
    mg::JsonArray pathList;
    for (const auto& p : paths) pathList.emplace_back(p);
    mg::JsonObject m;
    m["schema"] = "mg.evidence.export/1";
    m["rev"] = commit;
    m["paths"] = mg::Json(std::move(pathList));
    m["files"] = mg::Json(std::move(files));
    mg::Json manifest(std::move(m));
    if (!atomicWrite(out / "export-manifest.json", dumps(manifest, Form::Pretty)))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write export-manifest.json");
    return manifest;
}

}  // namespace mgevidence
