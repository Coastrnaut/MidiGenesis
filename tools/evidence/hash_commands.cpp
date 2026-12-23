// `mg_evidence sha256` and `mg_evidence lane-files` (chore, lead decision under the owner's overnight authorization of
// 2026-12-10, research conditions 1 and 2): the hashing and the git-pinned file listing of the 400 USD study scripts
// (scripts/experiments/study400), so that Python only parses arguments and calls this tool (governance.r7_thin_wrappers).
//
//   mg_evidence sha256 <file>...                     one lowercase sha256 hex line per file, in argument order
//   mg_evidence sha256 --stdin                       one line: the sha256 of the bytes read from stdin
//   mg_evidence sha256 --git-blob <repo> <rev>:<path>...
//                                                    one line per blob: the sha256 of the raw blob bytes as
//                                                    `git cat-file blob` gives them (no eol or other normalisation, so
//                                                    the value does not depend on core.autocrlf or the working tree)
//   mg_evidence lane-files --repo <repo> --rev <PIN> --root <dir>... [--name <glob>]... [--first-add] [--sha256] [--json]
//       The files of commit PIN under the roots (`--root .` is the whole tree), whose file name matches one of the
//       --name globs (`*` inside one name; default every file), sorted by path. Holdout folders are skipped before the
//       walk descends: the listing is `git diff-tree` of the empty tree against PIN with a pathspec exclude per holdout
//       folder name, any case (kHoldoutFolders below, the only place the names appear), so nothing under such a folder is ever
//       listed, read or hashed. --first-add adds each file's first-add time: the committer time (Unix seconds) of the
//       first commit up to PIN that added the path (`git log --reverse --diff-filter=A <PIN> -- <names>`, the same
//       holdout excludes; null when there is none). --sha256 adds the sha256 of each listed blob's raw bytes.
//       Text form: one line per file, "[<sha256>  ][<first-add seconds or ->  ]<path>". JSON (--json): the envelope
//       result {schema mg.evidence.lane_files/1, repo, rev (the full commit id), roots, names, files: [{path, sha256?,
//       first_add?}]}.
//   mg_evidence secret-sweep --repo <repo> --rev <rev> [--json]
//       The final secret sweep (MG-1329): the files of the commit through the same listing, every path with "holdout" in
//       it dropped before a file is read, every byte of every other file scanned whatever its name. Text: one line per
//       finding ("<path>:<offset>: key|key_file", never the value) and per skip (size_limit over 8 MiB, unreadable), then
//       "secret-sweep: clean|found|incomplete listed=<n> scanned=<n> skipped=<n>". Exit: 0 clean, 5 found (also when
//       something was skipped), 3 incomplete. The working tree is never read.
// Exit: 0 done, 2 usage, 3 io (a file, blob or revision that cannot be read), 7 refused (a holdout path or root).
// Portable standard C++ only; git starts through the allowlisted process helper (proc.h), which refuses '%', so no
// --format string is passed: commit times come from the committer line of `--pretty=raw`.
#include "cli.h"
#include "files.h"
#include "proc.h"
#include "refusals.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

namespace mgevidence {

namespace {

using mg::Json;

// Folder names never descended into (study400 manifest rule 5 and the standing holdout rule), matched by name ignoring
// case (Windows paths are case-insensitive): the pathspec uses git's icase magic and the component check lowercases.
const std::vector<std::string> kHoldoutFolders = {"holdout", "r6-holdout", "MidiGenesis-holdout-backup"};

[[noreturn]] void usage(const std::string& message) { throw EvidenceError(kExitUsage, "evidence.usage.argument", message); }

std::vector<std::string> splitPath(const std::string& p) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (start <= p.size()) {
        std::size_t end = p.find_first_of("/\\", start);
        if (end == std::string::npos) end = p.size();
        parts.push_back(p.substr(start, end - start));
        start = end + 1;
    }
    return parts;
}

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool holdoutComponent(const std::string& name) {
    const std::string n = lowerAscii(name);
    for (const auto& h : kHoldoutFolders)
        if (n == lowerAscii(h)) return true;
    return refusedComponent(name);
}

void refuseHoldout(const std::string& path, const std::string& position) {
    for (const auto& part : splitPath(path))
        if (holdoutComponent(part))
            throw EvidenceError(kExitRefused, "evidence.refused.holdout",
                                position + " names a holdout folder (never listed, read or hashed)");
}

std::string readStdin() {
#if defined(_WIN32)
    _setmode(_fileno(stdin), _O_BINARY);
#endif
    std::string data;
    char buf[65536];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, stdin)) > 0) data.append(buf, n);
    return data;
}

std::string resolveCommit(const fs::path& repo, const std::string& rev) {
    const auto r = runGit(repo, {"rev-parse", "--verify", "--quiet", rev + "^{commit}"});
    std::string sha = r.out;
    while (!sha.empty() && (sha.back() == '\n' || sha.back() == '\r')) sha.pop_back();
    if (r.rc != 0 || sha.empty()) throw EvidenceError(kExitIo, "evidence.io.git", "no commit " + rev + " in " + pathToUtf8(repo));
    return sha;
}

// Blob bytes for each object name (`<rev>:<path>` or a blob id) through one `git cat-file --batch`.
std::vector<std::string> catBlobs(const fs::path& repo, const std::vector<std::string>& names) {
    std::vector<std::string> blobs;
    if (names.empty()) return blobs;
    std::string in;
    for (const auto& n : names) {
        if (n.find('\n') != std::string::npos) usage("an object name holds a line break");
        in += n + "\n";
    }
    const auto cat = runGit(repo, {"cat-file", "--batch"}, in);
    if (cat.rc != 0) throw EvidenceError(kExitIo, "evidence.io.git", "git cat-file --batch failed in " + pathToUtf8(repo));
    std::size_t pos = 0;
    for (const auto& n : names) {
        const std::size_t nl = cat.out.find('\n', pos);
        if (nl == std::string::npos) throw EvidenceError(kExitIo, "evidence.io.git", "no blob for " + n);
        const std::string header = cat.out.substr(pos, nl - pos);  // <id> <type> <size> | <name> missing
        const std::size_t s1 = header.find(' '), s2 = header.rfind(' ');
        if (s1 == std::string::npos || s2 == s1 || header.compare(s1 + 1, s2 - s1 - 1, "blob") != 0)
            throw EvidenceError(kExitIo, "evidence.io.git", n + " is not a blob (" + header + ")");
        const std::size_t size = static_cast<std::size_t>(std::stoull(header.substr(s2 + 1)));
        if (nl + 1 + size > cat.out.size()) throw EvidenceError(kExitIo, "evidence.io.git", "short blob for " + n);
        blobs.push_back(cat.out.substr(nl + 1, size));
        pos = nl + 1 + size + 1;  // content, then LF
    }
    return blobs;
}

Outcome textLines(const std::vector<std::string>& lines, Json result) {
    std::string text;
    for (const auto& l : lines) text += l + "\n";
    Outcome o = Outcome::ok(std::move(result));
    o.text = text;
    return o;
}

Outcome runSha256(const Args& a) {
    const bool fromStdin = a.flag("stdin"), gitBlob = a.flag("git-blob");
    if (fromStdin && gitBlob) usage("--stdin and --git-blob exclude each other");
    std::vector<std::string> sums;
    mg::JsonArray items;
    if (fromStdin) {
        if (!a.positional.empty()) usage("--stdin takes no file");
        sums.push_back(sha256(readStdin()));
        mg::JsonObject o;
        o["source"] = "stdin";
        o["sha256"] = sums.back();
        items.emplace_back(std::move(o));
    } else if (gitBlob) {
        if (a.positional.size() < 2) usage("--git-blob needs <repo> <rev>:<path>...");
        const fs::path repo = pathFromUtf8(a.positional[0]);
        std::vector<std::string> specs(a.positional.begin() + 1, a.positional.end());
        for (std::size_t i = 0; i < specs.size(); ++i) {
            const std::size_t colon = specs[i].find(':');
            if (colon == std::string::npos || colon == 0) usage("argument " + std::to_string(i + 2) + " is not <rev>:<path>");
            refuseHoldout(specs[i].substr(colon + 1), "argument " + std::to_string(i + 2));
        }
        const auto blobs = catBlobs(repo, specs);
        for (std::size_t i = 0; i < specs.size(); ++i) {
            sums.push_back(sha256(blobs[i]));
            mg::JsonObject o;
            o["source"] = specs[i];
            o["sha256"] = sums.back();
            items.emplace_back(std::move(o));
        }
    } else {
        if (a.positional.empty()) usage("sha256 needs <file>..., --stdin or --git-blob <repo> <rev>:<path>...");
        for (std::size_t i = 0; i < a.positional.size(); ++i) {
            refuseHoldout(a.positional[i], "argument " + std::to_string(i + 1));
            const auto s = fileSha256(pathFromUtf8(a.positional[i]));
            if (!s) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + a.positional[i]);
            sums.push_back(*s);
            mg::JsonObject o;
            o["source"] = a.positional[i];
            o["sha256"] = *s;
            items.emplace_back(std::move(o));
        }
    }
    mg::JsonObject r;
    r["schema"] = "mg.evidence.sha256/1";
    r["items"] = Json(std::move(items));
    return textLines(sums, Json(std::move(r)));
}

void checkPattern(const std::string& s, const std::string& what, bool allowStar) {
    if (s.empty()) usage(what + " is empty");
    for (char c : s)
        if (c == '?' || c == '[' || c == ']' || c == '\\' || c == '\n' || c == '\r' || (c == '*' && !allowStar) ||
            (allowStar && c == '/'))
            usage(what + " '" + s + "' holds a character that is not allowed");
}

std::vector<std::string> holdoutExcludes() {
    std::vector<std::string> ex;
    for (const auto& n : kHoldoutFolders) ex.push_back(":(exclude,glob,icase)**/" + n + "/**");
    return ex;
}

// Commit time of the first commit up to `commit` that added each path matching the include pathspecs.
std::map<std::string, long long> firstAddTimes(const fs::path& repo, const std::string& commit,
                                               const std::vector<std::string>& include) {
    std::vector<std::string> args = {"log", "--reverse", "--diff-filter=A", "-z", "--name-only", "--pretty=raw", commit, "--"};
    for (const auto& s : include) args.push_back(s);
    for (const auto& s : holdoutExcludes()) args.push_back(s);
    const auto r = runGit(repo, args);
    if (r.rc != 0) throw EvidenceError(kExitIo, "evidence.io.git", "git log failed in " + pathToUtf8(repo));
    const std::string& s = r.out;
    std::map<std::string, long long> times;
    std::size_t pos = 0;
    while (pos < s.size()) {
        while (pos < s.size() && s[pos] == '\0') ++pos;
        if (pos >= s.size()) break;
        if (s.compare(pos, 7, "commit ") != 0)
            throw EvidenceError(kExitInternal, "evidence.internal.git", "unexpected git log output");
        long long when = -1;
        while (pos < s.size()) {  // header lines up to the blank line
            const std::size_t nl = s.find('\n', pos);
            if (nl == std::string::npos) throw EvidenceError(kExitInternal, "evidence.internal.git", "short git log output");
            const std::string line = s.substr(pos, nl - pos);
            pos = nl + 1;
            if (line.empty()) break;
            if (line.compare(0, 10, "committer ") == 0) {  // committer <name> <<email>> <seconds> <zone>
                const std::size_t z = line.rfind(' '), t = line.rfind(' ', z - 1);
                when = std::stoll(line.substr(t + 1, z - t - 1));
            }
        }
        while (s.compare(pos, 4, "    ") == 0) {  // message lines, each indented by four spaces
            const std::size_t nl = s.find('\n', pos);
            pos = nl == std::string::npos ? s.size() : nl + 1;
        }
        if (pos < s.size() && s[pos] == '\n') ++pos;
        while (pos < s.size()) {  // NUL-terminated paths; an empty one ends the commit
            std::size_t end = s.find('\0', pos);
            if (end == std::string::npos) end = s.size();
            const std::string path = s.substr(pos, end - pos);
            pos = end + 1;
            if (path.empty()) break;
            times.emplace(path, when);  // the oldest commit comes first (--reverse); later adds keep the first
            if (pos < s.size() && s[pos] == '\0') break;
        }
    }
    return times;
}

// Path -> blob id of every file of `commit` that matches the include pathspecs, holdout folders excluded by git. With
// dropNamed every other path with "holdout" anywhere in it, in any letter case, is dropped too (secret-sweep).
std::map<std::string, std::string> listTree(const fs::path& repo, const std::string& commit, const std::vector<std::string>& include,
                                            bool dropNamed) {
    std::vector<std::string> args = {"diff-tree", "-r", "-z", "--no-commit-id", "--no-renames"};
    const auto empty = runGit(repo, {"hash-object", "-t", "tree", "--stdin"}, std::string());
    std::string emptyTree = empty.out;
    while (!emptyTree.empty() && (emptyTree.back() == '\n' || emptyTree.back() == '\r')) emptyTree.pop_back();
    if (empty.rc != 0 || emptyTree.empty()) throw EvidenceError(kExitIo, "evidence.io.git", "git hash-object failed");
    args.push_back(emptyTree);
    args.push_back(commit);
    args.push_back("--");
    for (const auto& s : include) args.push_back(s);
    for (const auto& s : holdoutExcludes()) args.push_back(s);
    const auto diff = runGit(repo, args);
    if (diff.rc != 0) throw EvidenceError(kExitIo, "evidence.io.git", "git diff-tree failed in " + pathToUtf8(repo));

    std::map<std::string, std::string> files;
    std::size_t pos = 0;
    while (pos < diff.out.size()) {  // ":000000 <mode> <zero id> <blob id> A\0<path>\0"
        const std::size_t e1 = diff.out.find('\0', pos);
        if (e1 == std::string::npos) break;
        const std::string head = diff.out.substr(pos, e1 - pos);
        const std::size_t e2 = diff.out.find('\0', e1 + 1);
        const std::string path = diff.out.substr(e1 + 1, (e2 == std::string::npos ? diff.out.size() : e2) - e1 - 1);
        pos = e2 == std::string::npos ? diff.out.size() : e2 + 1;
        const std::vector<std::string> f = [&] {
            std::vector<std::string> w;
            std::size_t s = 0;
            while (s < head.size()) {
                std::size_t sp = head.find(' ', s);
                if (sp == std::string::npos) sp = head.size();
                w.push_back(head.substr(s, sp - s));
                s = sp + 1;
            }
            return w;
        }();
        if (f.size() < 5) throw EvidenceError(kExitInternal, "evidence.internal.git", "unexpected git diff-tree output");
        if (f[1] == "160000") continue;  // a submodule commit is not a file of this repository
        if (dropNamed && lowerAscii(path).find("holdout") != std::string::npos) continue;
        for (const auto& part : splitPath(path))
            if (holdoutComponent(part))  // never reached: the pathspec excludes these folders
                throw EvidenceError(kExitInternal, "evidence.internal.holdout", "a holdout path passed the exclude");
        files[path] = f[3];
    }
    return files;
}

Outcome runLaneFiles(const Args& a) {
    const auto repoArg = a.value("repo"), revArg = a.value("rev");
    if (!repoArg || !revArg) usage("lane-files needs --repo and --rev");
    const auto rootsIt = a.lists.find("root");
    if (rootsIt == a.lists.end() || rootsIt->second.empty()) usage("lane-files needs at least one --root");
    const fs::path repo = pathFromUtf8(*repoArg);
    std::vector<std::string> roots, names;
    for (std::string root : rootsIt->second) {
        while (root.size() > 1 && root.back() == '/') root.pop_back();
        while (root.size() > 1 && root.front() == '/') root.erase(0, 1);
        checkPattern(root, "--root", false);
        refuseHoldout(root, "--root " + root);
        roots.push_back(root);
    }
    if (auto it = a.lists.find("name"); it != a.lists.end())
        for (const auto& n : it->second) {
            checkPattern(n, "--name", true);
            names.push_back(n);
        }
    const std::string commit = resolveCommit(repo, *revArg);

    // Include pathspecs: every root (the whole tree for ".") times every name (every file when none is given).
    std::vector<std::string> include;
    for (const auto& root : roots) {
        const std::string base = root == "." ? "" : root + "/";
        if (names.empty()) include.push_back(":(glob)" + base + "**");
        else
            for (const auto& n : names) include.push_back(":(glob)" + base + "**/" + n);
    }
    const std::map<std::string, std::string> files = listTree(repo, commit, include, false);

    std::map<std::string, long long> times;
    if (a.flag("first-add")) {
        std::vector<std::string> byName;
        if (names.empty()) byName.push_back(":(glob)**");
        else
            for (const auto& n : names) byName.push_back(":(glob)**/" + n);
        times = firstAddTimes(repo, commit, byName);
    }
    std::vector<std::string> sums;
    if (a.flag("sha256")) {
        std::vector<std::string> ids;
        for (const auto& [path, id] : files) ids.push_back(id);
        for (const auto& b : catBlobs(repo, ids)) sums.push_back(sha256(b));
    }

    std::vector<std::string> lines;
    mg::JsonArray list;
    std::size_t i = 0;
    for (const auto& [path, id] : files) {
        std::string line;
        mg::JsonObject o;
        o["path"] = path;
        if (a.flag("sha256")) {
            line += sums[i] + "  ";
            o["sha256"] = sums[i];
        }
        if (a.flag("first-add")) {
            const auto t = times.find(path);
            line += (t == times.end() ? std::string("-") : std::to_string(t->second)) + "  ";
            o["first_add"] = t == times.end() ? Json() : Json(static_cast<std::int64_t>(t->second));
        }
        lines.push_back(line + path);
        list.emplace_back(std::move(o));
        ++i;
    }
    mg::JsonArray rootList, nameList;
    for (const auto& r : roots) rootList.emplace_back(r);
    for (const auto& n : names) nameList.emplace_back(n);
    mg::JsonObject r;
    r["schema"] = "mg.evidence.lane_files/1";
    r["repo"] = pathToUtf8(repo);
    r["rev"] = commit;
    r["roots"] = Json(std::move(rootList));
    r["names"] = Json(std::move(nameList));
    r["files"] = Json(std::move(list));
    return textLines(lines, Json(std::move(r)));
}

// ---- secret-sweep (MG-1329) ----
constexpr std::size_t kSweepFileBytes = 8u * 1024 * 1024;    // a larger file is a counted skip
constexpr std::size_t kSweepBatchBytes = 64u * 1024 * 1024;  // blobs read by one git call

bool lowerOrDigit(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); }
bool keyTail(char c) { return lowerOrDigit(c) || (c >= 'A' && c <= 'Z') || c == '_' || c == '-'; }

// Byte offsets of every Claude key shape (sk-ant-<3+ lower or digit>-<20+ letters, digits, _ or ->) that does not name
// itself a test key ("fake" or "not-real" in any letter case). Every byte is looked at; the file name plays no part.
std::vector<std::size_t> keyOffsets(const std::string& bytes) {
    static const std::string head = "sk-ant-";
    std::vector<std::size_t> found;
    for (std::size_t at = bytes.find(head); at != std::string::npos; at = bytes.find(head, at + 1)) {
        std::size_t e = at + head.size();
        const std::size_t kind = e;
        while (e < bytes.size() && lowerOrDigit(bytes[e])) ++e;
        if (e - kind < 3 || e >= bytes.size() || bytes[e] != '-') continue;
        const std::size_t tail = ++e;
        while (e < bytes.size() && keyTail(bytes[e])) ++e;
        if (e - tail < 20) continue;
        const std::string match = lowerAscii(bytes.substr(at, e - at));
        if (match.find("fake") == std::string::npos && match.find("not-real") == std::string::npos) found.push_back(at);
    }
    return found;
}

bool keyFileName(const std::string& path) {
    const std::string name = lowerAscii(path.substr(path.rfind('/') + 1));
    return name == "claude-api.txt" || name.ends_with(".keys.txt") || name.ends_with("-api-keys.txt");
}

// Blob id -> size through one `git cat-file --batch-check`; a blob git cannot read is left out.
std::map<std::string, std::size_t> blobSizes(const fs::path& repo, const std::map<std::string, std::string>& files) {
    std::map<std::string, std::size_t> sizes;
    if (files.empty()) return sizes;
    std::string in;
    for (const auto& [path, id] : files) in += id + "\n";
    const auto check = runGit(repo, {"cat-file", "--batch-check"}, in);
    if (check.rc != 0) throw EvidenceError(kExitIo, "evidence.io.git", "git cat-file --batch-check failed in " + pathToUtf8(repo));
    std::size_t pos = 0;
    while (pos < check.out.size()) {  // "<id> blob <size>" or "<id> missing"
        std::size_t nl = check.out.find('\n', pos);
        if (nl == std::string::npos) nl = check.out.size();
        const std::string line = check.out.substr(pos, nl - pos);
        pos = nl + 1;
        const std::size_t blob = line.find(" blob ");
        if (blob != std::string::npos) sizes[line.substr(0, blob)] = static_cast<std::size_t>(std::stoull(line.substr(blob + 6)));
    }
    return sizes;
}

Outcome runSecretSweep(const Args& a) {
    const auto repoArg = a.value("repo"), revArg = a.value("rev");
    if (!repoArg || !revArg) usage("secret-sweep needs --repo and --rev");
    if (lowerAscii(*repoArg).find("holdout") != std::string::npos)
        throw EvidenceError(kExitRefused, "evidence.refused.holdout", "--repo names a holdout folder (never listed, read or hashed)");
    const fs::path repo = pathFromUtf8(*repoArg);
    const std::string commit = resolveCommit(repo, *revArg);
    const auto files = listTree(repo, commit, {":(glob)**"}, true);
    const auto sizes = blobSizes(repo, files);

    std::vector<std::string> lines;
    mg::JsonArray list, skips, findings;
    std::size_t scanned = 0;
    const auto finding = [&](const std::string& path, std::size_t offset, const char* kind) {
        lines.push_back(path + ":" + std::to_string(offset) + ": " + kind);
        findings.emplace_back(mg::JsonObject{{"path", Json(path)}, {"offset", Json(static_cast<std::int64_t>(offset))}, {"kind", Json(kind)}});
    };
    std::vector<std::pair<std::string, std::string>> batch;  // path, blob id
    std::size_t batchBytes = 0;
    const auto scanBatch = [&] {
        std::vector<std::string> ids;
        for (const auto& [path, id] : batch) ids.push_back(id);
        const auto blobs = catBlobs(repo, ids);
        for (std::size_t i = 0; i < batch.size(); ++i) {
            const auto& path = batch[i].first;
            for (const std::size_t offset : keyOffsets(blobs[i])) finding(path, offset, "key");
            list.emplace_back(mg::JsonObject{{"path", Json(path)}, {"size", Json(static_cast<std::int64_t>(blobs[i].size()))}, {"sha256", Json(sha256(blobs[i]))}});
            ++scanned;
        }
        batch.clear();
        batchBytes = 0;
    };
    for (const auto& [path, id] : files) {
        if (keyFileName(path)) finding(path, 0, "key_file");
        const auto size = sizes.find(id);
        const char* reason = size == sizes.end() ? "unreadable" : size->second > kSweepFileBytes ? "size_limit" : nullptr;
        if (reason) {
            lines.push_back(path + ": skipped (" + reason + ")");
            skips.emplace_back(mg::JsonObject{{"path", Json(path)}, {"reason", Json(reason)}});
            list.emplace_back(mg::JsonObject{{"path", Json(path)}, {"size", size == sizes.end() ? Json() : Json(static_cast<std::int64_t>(size->second))}, {"sha256", Json()}});
            continue;
        }
        batch.emplace_back(path, id);
        batchBytes += size->second;
        if (batchBytes >= kSweepBatchBytes) scanBatch();
    }
    scanBatch();

    const std::string result = !findings.empty() ? "found" : !skips.empty() ? "incomplete" : "clean";
    lines.push_back("secret-sweep: " + result + " listed=" + std::to_string(files.size()) + " scanned=" + std::to_string(scanned) +
                    " skipped=" + std::to_string(skips.size()) + (files.empty() ? " (no files)" : ""));
    mg::JsonObject r;
    r["schema"] = "mg.evidence.secret_sweep/1";
    r["repo"] = pathToUtf8(repo);
    r["rev"] = commit;
    r["result"] = result;
    r["listed"] = static_cast<std::int64_t>(files.size());
    r["scanned"] = static_cast<std::int64_t>(scanned);
    r["skipped"] = static_cast<std::int64_t>(skips.size());
    r["files"] = Json(std::move(list));
    r["skips"] = Json(std::move(skips));
    r["findings"] = Json(std::move(findings));
    Outcome o = textLines(lines, Json(std::move(r)));
    o.exit = result == "found" ? kExitValidation : result == "incomplete" ? kExitIo : kExitOk;
    return o;
}

}  // namespace

std::vector<Command> hashCommands() {
    Command sha;
    sha.name = "sha256";
    sha.summary = "lowercase sha256 hex lines of files, of stdin, or of git blobs (raw blob bytes, no eol normalisation)";
    sha.schema = "mg.evidence.sha256/1";
    sha.usage = "<file>... | --stdin | --git-blob <repo> <rev>:<path>...";
    sha.flagOptions = {"stdin", "git-blob"};
    sha.minPositional = 0;
    sha.maxPositional = 100000;
    sha.run = runSha256;

    Command lane;
    lane.name = "lane-files";
    lane.summary = "files of a pinned commit under the roots (holdout folders excluded by name), optional first-add time and sha256";
    lane.schema = "mg.evidence.lane_files/1";
    lane.usage = "--repo <repo> --rev <PIN> --root <dir>... [--name <glob>]... [--first-add] [--sha256]";
    lane.valueOptions = {"repo", "rev"};
    lane.listOptions = {"root", "name"};
    lane.flagOptions = {"first-add", "sha256"};
    lane.run = runLaneFiles;

    Command sweep;
    sweep.name = "secret-sweep";
    sweep.summary = "scan every byte of every tracked file of a commit for Claude keys (paths naming a holdout are never listed or read)";
    sweep.schema = "mg.evidence.secret_sweep/1";
    sweep.usage = "--repo <repo> --rev <rev>";
    sweep.valueOptions = {"repo", "rev"};
    sweep.run = runSecretSweep;
    return {sha, lane, sweep};
}

}  // namespace mgevidence
