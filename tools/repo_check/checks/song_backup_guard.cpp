// song-backup-guard (MG-1836, MG-4730; CTest repo_check.cleanup_requires_song_backup, repo_check.cleanup_unindexed_songs
// and governance.song_backup_guard_selftest). Before a worktree is removed, no song may be lost with it:
// - every experiment song listed in a song index under it (MG-3456: <entry>/songs/index.csv, rows `path,sha256,bytes`,
//   path relative to the entry folder) must be in the backup (MG-1807: copies keep their relative paths) at the same path
//   relative to the worktree root, with the listed size and SHA-256;
// - every song file found in the worktree (kSongEndings, any letter case, ignored folders included) must be in Git with
//   exactly these bytes, or in the backup at the same path with the same SHA-256.
// cmake/worktree_cleanup.cmake runs this check, answers the questions that need Git, and removes the worktree only then.
//
//   mg_repo_check song-backup-guard --worktree DIR (--backup DIR | --no-backup) [--tracked FILE]
//                 [--test-output NAME,NAME] [--closed-out FILE] [--self-test]
//
// --tracked: `git diff-tree -r -z` from the empty tree to the commit that stays: the songs and indexes that are in Git. The
//   object id is computed here from the bytes on disk, so nothing depends on Git's index. An index in Git isn't read.
// --test-output: names of folders directly in a build tree of this worktree into which only tests write; not entered.
// --closed-out: file for the paths of entries with a closed name (one on each line); the caller must judge them. Without
//   it such an entry is refused here.
// --no-backup: there is no backup, so each song that isn't in Git is absent.
//
// Output: "song backup guard: OK <n> songs in <m> indexes, <k> songs in no index, <g> songs in Git" (exit 0); one
// "MISSING <rel> absent" or "MISSING <rel> sha256 differs" line per song not confirmed, every one of them, then a summary
// line (exit 1); "REFUSED <reason>" lines (bad_args, holdout_path, missing_backup, overlap, malformed_index <rel>,
// unreadable <rel>, link <rel>, closed_name) (exit 2). A backed-up file that exists but cannot be read counts as absent.
// Each entry is decided on by its name before it is entered: a folder or song file whose name contains "holdout" in any
// letter case is never opened or named, .git is never entered. Symbolic links are passed over (a removal takes only the
// link); a junction or anything else that is neither file nor folder is refused. A row whose path contains "holdout" or a
// `..` part makes its index malformed and is never opened. The backup is only read. No network, no process start.
// Contracts: specs/1836-mg-1836-song-workspace-operator-persist/contracts/cleanup.md and
// specs/4730-mg-4730-unindexed-songs-block-worktree-removal/contracts/guard.md.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <system_error>

#include "midigenesis/core/project.h"
#include "release_util.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

bool hasHoldout(std::string_view s) { return asciiLower(s).find("holdout") != std::string::npos; }

// The endings are also in cmake/song_folders.cmake (MG_SONG_ENDINGS).
constexpr std::string_view kSongEndings[] = {".mid", ".midi", ".mgl", ".mgchart", ".mgproj", ".mgarchive"};

bool isSong(std::string_view name) {
    const std::string low = asciiLower(name);
    return std::any_of(std::begin(kSongEndings), std::end(kSongEndings), [&](std::string_view e) {
        return low.size() >= e.size() && std::string_view(low).substr(low.size() - e.size()) == e;
    });
}

// Self-test only: every folder that the walk opened.
std::vector<std::string>* openedFolders = nullptr;

struct Options {
    std::string worktree, backup, tracked, closedOut;
    bool noBackup = false;
    std::set<std::string> testOutput;
};

// Git's list: path -> object id, from `git diff-tree -r -z` (":<mode> <mode> <id> <id> A", then the path, each ended by a
// zero byte). Only ordinary files count. False when the text has another form.
bool parseTracked(const std::string& text, std::map<std::string, std::string>& out) {
    std::size_t at = 0;
    while (at < text.size()) {
        const auto metaEnd = text.find('\0', at);
        const auto pathEnd = metaEnd == std::string::npos ? metaEnd : text.find('\0', metaEnd + 1);
        if (pathEnd == std::string::npos || text[at] != ':') return false;
        const std::string meta = text.substr(at + 1, metaEnd - at - 1);
        const std::string path = text.substr(metaEnd + 1, pathEnd - metaEnd - 1);
        std::vector<std::string> parts;
        std::size_t start = 0;
        while (start <= meta.size()) {
            const auto end = std::min(meta.find(' ', start), meta.size());
            parts.push_back(meta.substr(start, end - start));
            start = end + 1;
        }
        if (parts.size() != 5 || path.empty()) return false;
        if (parts[1] == "100644" || parts[1] == "100755") out[path] = parts[3];
        at = pathEnd + 1;
    }
    return true;
}

std::string blobId(const std::string& bytes) {
    std::string object = "blob " + std::to_string(bytes.size());
    object += '\0';
    return rel::sha1Hex(object + bytes);
}

// True when the commit's object holds these bytes, or holds them with LF where every line on disk ends with CR LF (Git's own
// conversion at a checkout, which gives back the same bytes).
bool sameAsGit(const std::string& bytes, const std::string& id) {
    if (blobId(bytes) == id) return true;
    std::string lf;
    lf.reserve(bytes.size());
    bool any = false;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (bytes[i] == '\n') return false;  // a line that ends with LF alone: the conversion couldn't be undone
        if (bytes[i] == '\r') {
            if (i + 1 >= bytes.size() || bytes[i + 1] != '\n') return false;
            any = true;
            ++i;
        }
        lf += bytes[i];
    }
    return any && blobId(lf) == id;
}

struct Guard {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

struct Row {
    std::string rel;  // relative to the worktree root, '/' separated
    std::string sha256;
    std::uint64_t bytes = 0;
};

bool isLowerHex64(std::string_view s) {
    return s.size() == 64 &&
           std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

bool isDecimal(std::string_view s) {
    return !s.empty() && s.size() <= 19 && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; });
}

// A row path is safe when it is relative, '/' separated, holds no empty, "." or ".." part and no "holdout".
bool safeRowPath(std::string_view p) {
    if (p.empty() || p.front() == '/' || p.find('\\') != std::string_view::npos || p.find(':') != std::string_view::npos)
        return false;
    if (hasHoldout(p)) return false;
    std::size_t start = 0;
    while (true) {
        const std::size_t slash = p.find('/', start);
        const std::string_view part = p.substr(start, slash == std::string_view::npos ? std::string_view::npos : slash - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (slash == std::string_view::npos) return true;
        start = slash + 1;
    }
}

// Parses one index; false when malformed (nothing of it is used then).
bool parseIndex(const std::string& text, const std::string& entryRel, std::vector<Row>& rows) {
    const auto lines = splitLines(text);
    if (lines.empty() || lines[0] != "path,sha256,bytes") return false;
    std::vector<Row> out;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        const std::string& l = lines[i];
        if (l.empty()) continue;
        const auto c1 = l.find(',');
        const auto c2 = c1 == std::string::npos ? std::string::npos : l.find(',', c1 + 1);
        if (c2 == std::string::npos || l.find(',', c2 + 1) != std::string::npos) return false;
        const std::string path = l.substr(0, c1), sha = l.substr(c1 + 1, c2 - c1 - 1), bytes = l.substr(c2 + 1);
        if (!safeRowPath(path) || !isLowerHex64(sha) || !isDecimal(bytes)) return false;
        out.push_back({entryRel.empty() ? path : entryRel + "/" + path, sha, std::stoull(bytes)});
    }
    rows.insert(rows.end(), out.begin(), out.end());
    return true;
}

// True when a equals b or lies inside it (by path parts, after normalisation).
bool within(const fs::path& a, const fs::path& b) {
    auto ia = a.begin();
    for (auto ib = b.begin(); ib != b.end(); ++ib, ++ia) {
        if (ib->empty()) continue;  // trailing separator
        if (ia == a.end() || *ia != *ib) return false;
    }
    return true;
}

fs::path normal(const fs::path& p) {
    std::error_code ec;
    fs::path n = fs::weakly_canonical(fs::absolute(p, ec), ec);
    if (ec) n = fs::absolute(p, ec).lexically_normal();
    return n;
}

// A build tree of this worktree: its cache says that it was configured from here.
bool isOwnBuildTree(const fs::path& dir, const fs::path& wt) {
    const auto cache = readText(dir / "CMakeCache.txt");
    if (!cache) return false;
    for (const auto& line : splitLines(*cache)) {
        if (line.rfind("CMAKE_HOME_DIRECTORY:", 0) != 0) continue;
        const auto eq = line.find('=');
        std::error_code ec;
        return eq != std::string::npos && eq + 1 < line.size() && fs::equivalent(pathFromUtf8(line.substr(eq + 1)), wt, ec) && !ec;
    }
    return false;
}

const std::string kClosedName =
    "closed_name (this worktree holds a folder or song file that may not be opened, and Git doesn't have all of it; it was "
    "not looked at)";

Guard guard(const Options& o) {
    Guard g;
    auto refuse = [&](std::string reason) {
        g.exit = kExitError;
        g.lines.push_back("REFUSED " + reason);
        return g;
    };
    if (o.worktree.empty() || o.backup.empty() == !o.noBackup)
        return refuse("bad_args (--worktree DIR and either --backup DIR or --no-backup are required)");
    // Decided on the given text and the resolved path, before anything under either folder is entered.
    if (hasHoldout(o.worktree) || hasHoldout(o.backup)) return refuse("holdout_path");
    const fs::path wt = normal(pathFromUtf8(o.worktree));
    if (hasHoldout(utf8(wt))) return refuse("holdout_path");
    std::error_code ec;
    if (!fs::is_directory(wt, ec)) return refuse("bad_args (the worktree folder does not exist)");
    fs::path bk;
    if (!o.noBackup) {
        bk = normal(pathFromUtf8(o.backup));
        if (hasHoldout(utf8(bk))) return refuse("holdout_path");
        if (!fs::is_directory(bk, ec)) return refuse("missing_backup");
        if (within(wt, bk) || within(bk, wt)) return refuse("overlap");
    }
    std::map<std::string, std::string> tracked;
    if (!o.tracked.empty()) {
        const auto text = readText(pathFromUtf8(o.tracked));
        if (!text || !parseTracked(*text, tracked)) return refuse("bad_args (Git's list can't be read)");
    }

    // Walk the worktree one folder at a time; each entry's name is decided on before it is entered.
    std::vector<Row> rows;
    std::vector<std::string> malformed, refused, closed;
    std::vector<std::pair<std::string, fs::path>> songs;
    std::size_t indexes = 0, inGit = 0;
    auto isInGit = [&](const std::string& songRel, const std::string& bytes) {
        const auto it = tracked.find(songRel);
        return it != tracked.end() && sameAsGit(bytes, it->second);
    };
    bool closedHere = false;  // an entry with a closed name that the caller can't judge
    std::vector<fs::path> todo{wt};
    while (!todo.empty()) {
        const fs::path dir = todo.back();
        todo.pop_back();
        if (openedFolders) openedFolders->push_back(relPosix(wt, dir));
        const bool buildTree = !o.testOutput.empty() && dir.parent_path() == wt / "build" && isOwnBuildTree(dir, wt);
        std::vector<fs::path> subdirs;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            const fs::directory_entry& e = *it;
            const std::string name = utf8(e.path().filename());
            std::error_code sec;
            const fs::file_type type = e.symlink_status(sec).type();
            if (type == fs::file_type::symlink) continue;
            const bool folder = type == fs::file_type::directory;
            const bool file = type == fs::file_type::regular;
            if (hasHoldout(name)) {
                if (file && !isSong(name)) continue;
                const std::string songRel = relPosix(wt, e.path());
                if ((!folder && !file) || o.closedOut.empty() || songRel.find_first_of(";[]\r\n\\\"") != std::string::npos)
                    closedHere = true;
                else
                    closed.push_back(songRel);
            } else if (sec) {
                refused.push_back("unreadable " + relPosix(wt, e.path()));
            } else if (folder) {
                if (name != ".git" && !(buildTree && o.testOutput.count(name))) subdirs.push_back(e.path());
            } else if (!file) {
                refused.push_back("link " + relPosix(wt, e.path()) +
                                  " (it is not followed; take the link itself away first)");
            } else if (isSong(name)) {
                songs.emplace_back(relPosix(wt, e.path()), e.path());
            }
        }
        if (ec) refused.push_back("unreadable " + relPosix(wt, dir));
        std::sort(subdirs.begin(), subdirs.end());
        for (auto i = subdirs.rbegin(); i != subdirs.rend(); ++i) todo.push_back(*i);
        if (dir.filename() == "songs" && dir != wt) {
            const fs::path index = dir / "index.csv";
            if (fs::is_regular_file(index, ec)) {
                const std::string indexRel = relPosix(wt, index);
                const auto text = readText(index);
                if (text && isInGit(indexRel, *text)) continue;  // Git keeps it; its songs are found by the walk
                ++indexes;
                std::string entryRel = relPosix(wt, dir.parent_path());
                if (entryRel == ".") entryRel.clear();
                if (!text || !parseIndex(*text, entryRel, rows)) malformed.push_back(indexRel);
            }
        }
    }
    if (!malformed.empty()) {
        std::sort(malformed.begin(), malformed.end());
        for (const auto& m : malformed) g.lines.push_back("REFUSED malformed_index " + m);
        g.exit = kExitError;
        return g;
    }
    // Path -> why it isn't confirmed (empty: confirmed); each song once.
    std::map<std::string, std::string> verdict;
    for (const auto& r : rows) {
        std::string reason;
        std::error_code fec;
        const fs::path target = bk / pathFromUtf8(r.rel);
        if (o.noBackup || !fs::is_regular_file(target, fec)) {
            reason = "absent";
        } else if (fs::file_size(target, fec) != r.bytes || fec) {
            reason = fec ? "absent" : "sha256 differs";  // the size is the quick first test
        } else {
            const auto h = mg::sha256File(utf8(target));
            if (!h.ok()) reason = "absent";
            else if (h.value().first != r.sha256) reason = "sha256 differs";
        }
        auto& v = verdict[r.rel];
        if (v.empty()) v = reason;
    }
    const std::size_t indexed = verdict.size();
    // The songs as they lie on disk: a file that was changed after its index was written is caught here too.
    for (const auto& [songRel, path] : songs) {
        const auto bytes = readText(path);
        if (!bytes) {
            refused.push_back("unreadable " + songRel);
            continue;
        }
        if (isInGit(songRel, *bytes)) {
            ++inGit;
            continue;
        }
        std::string reason;
        std::error_code fec;
        const fs::path target = bk / pathFromUtf8(songRel);
        if (o.noBackup || !fs::is_regular_file(target, fec)) {
            reason = "absent";
        } else {
            const auto h = mg::sha256File(utf8(target));
            if (!h.ok()) reason = "absent";
            else if (h.value().first != mg::sha256Hex(*bytes)) reason = "sha256 differs";
        }
        auto& v = verdict[songRel];
        if (v.empty()) v = reason;
    }
    std::size_t missing = 0;
    for (const auto& [songRel, reason] : verdict) {
        if (reason.empty()) continue;
        ++missing;
        g.lines.push_back("MISSING " + songRel + " " + reason);
    }
    std::sort(refused.begin(), refused.end());
    for (const auto& r : refused) g.lines.push_back("REFUSED " + r);
    if (closedHere) g.lines.push_back("REFUSED " + kClosedName);
    if (!o.closedOut.empty()) {
        std::sort(closed.begin(), closed.end());
        std::string text;
        for (const auto& c : closed) text += c + "\n";
        if (!writeText(pathFromUtf8(o.closedOut), text)) return refuse("bad_args (the file for closed names can't be written)");
    }
    if (missing > 0) {
        g.exit = kExitDefects;
        g.lines.push_back("song backup guard: " + std::to_string(missing) + " of " + std::to_string(verdict.size()) +
                          " songs not confirmed in the backup; nothing may be removed");
    }
    if (!refused.empty() || closedHere) g.exit = kExitError;
    if (g.exit == kExitOk)
        g.lines.push_back("song backup guard: OK " + std::to_string(rows.size()) + " songs in " + std::to_string(indexes) +
                          " indexes, " + std::to_string(verdict.size() - indexed) + " songs in no index, " +
                          std::to_string(inGit) + " songs in Git");
    return g;
}

int run(const Context& ctx) {
    Options o;
    o.worktree = optionValue(ctx, "--worktree");
    o.backup = optionValue(ctx, "--backup");
    o.tracked = optionValue(ctx, "--tracked");
    o.closedOut = optionValue(ctx, "--closed-out");
    o.noBackup = std::find(ctx.args.begin(), ctx.args.end(), "--no-backup") != ctx.args.end();
    const std::string names = optionValue(ctx, "--test-output");
    for (std::size_t at = 0; at < names.size();) {
        const auto end = std::min(names.find(',', at), names.size());
        if (end > at) o.testOutput.insert(names.substr(at, end - at));
        at = end + 1;
    }
    const Guard g = guard(o);
    for (const auto& l : g.lines) std::cout << l << "\n";
    return g.exit;
}

// ---------------------------------------------------------------------------------------------------------------
// planted cases

std::string indexText(const std::vector<std::pair<std::string, std::string>>& songs) {
    std::string t = "path,sha256,bytes\n";
    for (const auto& [p, body] : songs) t += p + "," + mg::sha256Hex(body) + "," + std::to_string(body.size()) + "\n";
    return t;
}

void selfTest(Cases& c, const Context&) {
    const std::vector<std::pair<std::string, std::string>> songs = {
        {"run1/songs/a.mid", "MThd-a"}, {"run1/songs/b.mid", "MThd-bb"}, {"run2/songs/c.mid", "MThd-ccc"}};
    const std::string entry = "out/experiments/E01";
    auto setup = [&](TempTree& t, bool backupAll) {
        t.write("wt/" + entry + "/songs/index.csv", indexText(songs));
        for (const auto& [p, body] : songs) {
            t.write("wt/" + entry + "/" + p, body);
            if (backupAll) t.write("bk/" + entry + "/" + p, body);
        }
        t.write("bk/README.txt", "backup");
    };
    auto runOn = [](const TempTree& t, const std::string& wt = "wt", const std::string& bk = "bk") {
        Context k;
        k.root = t.root();
        k.args = {"--worktree", utf8(t.root() / pathFromUtf8(wt)), "--backup", utf8(t.root() / pathFromUtf8(bk))};
        return runCaptured(&run, k);
    };
    auto count = [](const Outcome& o, std::string_view prefix) {
        return std::count_if(o.lines.begin(), o.lines.end(),
                             [&](const std::string& l) { return l.rfind(prefix, 0) == 0; });
    };
    const std::string relC = entry + "/run2/songs/c.mid";
    const std::string relA = entry + "/run1/songs/a.mid";
    {
        TempTree t("song_backup_ok");
        setup(t, true);
        const auto o = runOn(t);
        c.expect("all-backed-up", o.exit == kExitOk && o.contains("song backup guard: OK 3 songs in 1 indexes"));
    }
    {
        TempTree t("song_backup_absent");
        setup(t, true);
        t.remove("bk/" + relC);
        const auto o = runOn(t);
        c.expect("absent", o.exit == kExitDefects && o.contains("MISSING " + relC + " absent") && count(o, "MISSING ") == 1,
                 "one absent song is named, nothing else");
    }
    {
        TempTree t("song_backup_differs");
        setup(t, true);
        t.write("bk/" + relC, "MThd-xyz");  // same size, other bytes: only the SHA-256 tells
        const auto o = runOn(t);
        c.expect("sha256-differs", o.exit == kExitDefects && o.contains("MISSING " + relC + " sha256 differs"),
                 "a same-size file with other bytes is caught by its SHA-256");
    }
    {
        TempTree t("song_backup_several");
        setup(t, true);
        t.remove("bk/" + relC);
        t.write("bk/" + relA, "other");
        const auto o = runOn(t);
        c.expect("several", o.exit == kExitDefects && count(o, "MISSING ") == 2 && o.contains("MISSING " + relA + " sha256 differs") &&
                                o.contains("MISSING " + relC + " absent"),
                 "every problem is named, not only the first");
    }
    {
        TempTree t("song_backup_none");
        t.write("wt/src/x.txt", "no songs");
        t.write("bk/README.txt", "backup");
        const auto o = runOn(t);
        c.expect("no-index", o.exit == kExitOk && o.contains("song backup guard: OK 0 songs in 0 indexes, 0 songs in no "
                                                             "index, 0 songs in Git"));
    }
    for (const auto& [name, text] : std::vector<std::pair<std::string, std::string>>{
             {"malformed-header", "path,sha,bytes\n"},
             {"malformed-hash", "path,sha256,bytes\nrun1/songs/a.mid,ABC,6\n"},
             {"malformed-dotdot", "path,sha256,bytes\n../x.mid," + mg::sha256Hex("x") + ",1\n"},
             {"malformed-holdout-row", "path,sha256,bytes\nHoldOut/x.mid," + mg::sha256Hex("x") + ",1\n"}}) {
        TempTree t("song_backup_malformed");
        setup(t, true);
        t.write("wt/" + entry + "/songs/index.csv", text);
        const auto o = runOn(t);
        c.expect(name, o.exit == kExitError && o.contains("REFUSED malformed_index " + entry + "/songs/index.csv") &&
                           count(o, "MISSING ") == 0);
    }
    // MG-4730: songs in no index. runWith adds arguments to the usual two folders.
    auto runWith = [](const TempTree& t, std::vector<std::string> more, bool backup = true) {
        Context k;
        k.root = t.root();
        k.args = {"--worktree", utf8(t.root() / "wt")};
        if (backup) k.args.insert(k.args.end(), {"--backup", utf8(t.root() / "bk")});
        k.args.insert(k.args.end(), more.begin(), more.end());
        return runCaptured(&run, k);
    };
    {
        // Closed names in several letter cases: never opened (the unreadable index in one would refuse as malformed, and
        // every opened folder is on record), never named.
        TempTree t("song_backup_closed_folder");  // the temporary root itself must not hold the word
        setup(t, true);
        t.write("wt/out/r6-HOLDOUT/E9/songs/index.csv", "not an index\n");
        t.write("wt/out/Holdout2/deep/x.mid", "MThd-x");
        t.write("wt/src/my-holdOut.mid", "MThd-y");
        t.write("wt/src/holdout-notes.txt", "no song, so nobody minds\n");
        std::vector<std::string> opened;
        openedFolders = &opened;
        const auto o = runOn(t);
        const auto handed = runWith(t, {"--closed-out", utf8(t.root() / "closed.txt")});
        openedFolders = nullptr;
        auto silent = [](const std::vector<std::string>& lines) {
            return std::none_of(lines.begin(), lines.end(), [](const std::string& l) { return hasHoldout(l); });
        };
        c.expect("holdout-not-entered", o.exit == kExitError && o.contains("REFUSED closed_name") && silent(o.lines) &&
                                            count(o, "REFUSED ") == 1);
        c.expect("holdout-never-opened", !opened.empty() && silent(opened), "no folder with a closed name was opened");
        c.expect("closed-out", handed.exit == kExitOk && silent(handed.lines) &&
                                   readText(t.root() / "closed.txt") ==
                                       std::optional<std::string>("out/Holdout2\nout/r6-HOLDOUT\nsrc/my-holdOut.mid\n"),
                 "the caller gets every closed entry and the output says nothing about them");
        t.write("wt/src/a;holdout.mid", "MThd-z");
        c.expect("closed-odd-name", runWith(t, {"--closed-out", utf8(t.root() / "closed.txt")}).contains("REFUSED closed_name"),
                 "a closed name that can't be handed over is refused here");
    }
    {
        // Every ending, any letter case, an empty file; each is named once and in order.
        TempTree t("song_backup_no_index");
        const std::vector<std::string> names = {"A.MID", "b.midi", "c.mgl", "d.MgChart", "e.mgproj", "f \xC3\xBC.mid",
                                                "g.MGArchive"};
        for (const auto& n : names) t.write("wt/out/x/" + n, n == "c.mgl" ? "" : "song " + n);
        t.write("wt/out/x/notes.txt", "no song");
        t.write("wt/out/x/mid", "no song either");
        t.write("bk/README.txt", "backup");
        const auto none = runOn(t);
        bool all = none.exit == kExitDefects && count(none, "MISSING ") == static_cast<std::ptrdiff_t>(names.size()) &&
                   none.contains("7 of 7 songs not confirmed in the backup; nothing may be removed");
        for (const auto& n : names) all = all && none.contains("MISSING out/x/" + n + " absent");
        c.expect("unindexed-named", all, "every song in no index is named");
        c.expect("unindexed-no-backup", runWith(t, {"--no-backup"}, false).lines == none.lines, "no backup: all are absent");
        for (const auto& n : names) t.write("bk/out/x/" + n, n == "c.mgl" ? "" : "song " + n);
        const auto ok = runOn(t);
        c.expect("unindexed-backed-up", ok.exit == kExitOk && ok.contains("OK 0 songs in 0 indexes, 7 songs in no index"));
        t.write("bk/out/x/b.midi", "song B.midi");  // the same size
        t.write("bk/out/x/e.mgproj", "song");       // a copy that was broken off
        const auto differs = runOn(t);
        c.expect("unindexed-differs", differs.exit == kExitDefects && count(differs, "MISSING ") == 2 &&
                                          differs.contains("MISSING out/x/b.midi sha256 differs") &&
                                          differs.contains("MISSING out/x/e.mgproj sha256 differs"));
    }
    {
        // A song that was changed after its index was written: the index alone would call it safe.
        TempTree t("song_backup_late_change");
        setup(t, true);
        t.write("wt/" + relA, "MThd-A");
        const auto o = runOn(t);
        c.expect("changed-after-index", o.exit == kExitDefects && count(o, "MISSING ") == 1 &&
                                            o.contains("MISSING " + relA + " sha256 differs"));
    }
    {
        // Git's list: the object id decides, not the path.
        c.expect("blob-id", blobId("") == "e69de29bb2d1d6434b8b29ae775ad8c2e48c5391" && blobId("song\n") == "16b14b709de5521fa34bc9ab03c7eb0dba5cc710",
                 "the object ids are the ones that `git hash-object` gives");
        TempTree t("song_backup_git");
        t.write("bk/README.txt", "backup");
        auto line = [](const std::string& path, const std::string& body, const std::string& mode = "100644") {
            return ":000000 " + mode + " " + std::string(40, '0') + " " + blobId(body) + " A" + std::string(1, '\0') + path +
                   std::string(1, '\0');
        };
        t.write("wt/t/same.mid", "MThd-1");
        t.write("wt/t/crlf.mgl", "a\r\nb\r\n");
        t.write("list", line("t/same.mid", "MThd-1") + line("t/crlf.mgl", "a\nb\n") + line("t/gone.mid", "MThd-9"));
        const std::vector<std::string> with = {"--tracked", utf8(t.root() / "list")};
        const auto same = runWith(t, with);
        c.expect("git-same", same.exit == kExitOk && same.contains("0 songs in no index, 2 songs in Git"));
        t.write("wt/t/same.mid", "MThd-2");
        t.write("wt/t/crlf.mgl", "a\r\nb\n");  // mixed line ends: Git would write something else
        t.write("wt/t/link.mid", "MThd-3");
        t.write("list", line("t/same.mid", "MThd-1") + line("t/crlf.mgl", "a\nb\n") + line("t/link.mid", "MThd-3", "120000"));
        const auto changed = runWith(t, with);
        c.expect("git-changed", changed.exit == kExitDefects && count(changed, "MISSING ") == 3,
                 "a changed tracked song isn't safe, and a link in Git isn't a song");
        t.write("list", "not a list");
        c.expect("git-bad-list", runWith(t, with).contains("REFUSED bad_args (Git's list can't be read)"));
        c.expect("git-no-list", runWith(t, {"--tracked", utf8(t.root() / "absent")}).exit == kExitError);
        // An index that Git has as it is belongs to Git, not to a session.
        TempTree u("song_backup_git_index");
        u.write("bk/README.txt", "backup");
        u.write("wt/t/songs/index.csv", "not an index\n");
        u.write("list", line("t/songs/index.csv", "not an index\n"));
        const std::vector<std::string> withU = {"--tracked", utf8(u.root() / "list")};
        c.expect("git-index", runWith(u, withU).exit == kExitOk);
        u.write("wt/t/songs/index.csv", "changed\n");
        c.expect("git-index-changed", runWith(u, withU).contains("REFUSED malformed_index t/songs/index.csv"));
    }
    {
        // Test output folders: only the listed names, only directly in a build tree of this worktree.
        TempTree t("song_backup_build");
        t.write("bk/README.txt", "backup");
        const std::string home = "CMAKE_HOME_DIRECTORY:INTERNAL=";
        t.write("wt/build/ninja/CMakeCache.txt", "# cache\n" + home + utf8(t.root() / "wt") + "\n");
        t.write("wt/build/ninja/tests/x/a.mid", "MThd-a");
        const std::vector<std::string> with = {"--test-output", "tests,evidence"};
        c.expect("test-output", runWith(t, with).exit == kExitOk);
        c.expect("test-output-not-given", runWith(t, {}).exit == kExitDefects);
        t.write("wt/build/ninja/Release/b.mid", "MThd-b");
        t.write("wt/build/ninja/ctl-dev/tests/c.mid", "MThd-c");
        t.write("wt/build/other/CMakeCache.txt", home + utf8(t.root() / "bk") + "\n");
        t.write("wt/build/other/tests/d.mid", "MThd-d");
        t.write("wt/build/none/tests/e.mid", "MThd-e");
        t.write("wt/tests/f.mid", "MThd-f");
        const auto o = runWith(t, with);
        c.expect("test-output-only-there", o.exit == kExitDefects && count(o, "MISSING ") == 5 && !o.contains("a.mid"),
                 "a hand-made folder, a foreign cache and no cache aren't exempt");
    }
    {
        // What can't be read is refused, and the songs beside it are still named.
        TempTree t("song_backup_unreadable");
        t.write("bk/README.txt", "backup");
        t.write("wt/out/a.mid", "MThd-a");
        t.write("wt/shut/b.mid", "MThd-b");
        std::error_code ec;
        fs::permissions(t.root() / "wt/shut", fs::perms::none, ec);
        fs::directory_iterator probe(t.root() / "wt/shut", ec);
        if (ec) {  // Windows, and a super-user elsewhere, can still list it
            const auto o = runOn(t);
            c.expect("unreadable", o.exit == kExitError && o.contains("REFUSED unreadable shut") && o.contains("MISSING out/a.mid absent"));
        }
        fs::permissions(t.root() / "wt/shut", fs::perms::owner_all, ec);
    }
    {
        TempTree t("song_backup_refusals");
        setup(t, true);
        c.expect("missing-backup", runOn(t, "wt", "nope").contains("REFUSED missing_backup"));
        c.expect("overlap-inside", runOn(t, "wt", "wt/out").contains("REFUSED overlap"));
        c.expect("overlap-equal", runOn(t, "wt", "wt").contains("REFUSED overlap"));
        c.expect("overlap-contains", runOn(t, "wt/out", "wt").contains("REFUSED overlap"));
        c.expect("holdout-path", runOn(t, "wt", "bk/holdout-copy").contains("REFUSED holdout_path"));
        Context k;
        k.root = t.root();
        const auto o = runCaptured(&run, k);
        c.expect("bad-args", o.exit == kExitError && o.contains("REFUSED bad_args"));
    }
    {
        // The backup is only read: every file and folder in it is the same after a passing and a failing run, and no
        // file was added (FR-012).
        TempTree t("song_backup_readonly");
        setup(t, true);
        const auto backupState = [&t] {
            std::map<std::string, std::string> state;
            std::error_code ec;
            for (fs::recursive_directory_iterator it(t.root() / "bk", ec), end; !ec && it != end; it.increment(ec)) {
                std::string bytes = "<not a file>";
                if (it->is_regular_file(ec)) {
                    if (const auto text = readText(it->path())) bytes = *text;
                }
                state[utf8(it->path())] = bytes;
            }
            return state;
        };
        const auto beforePass = backupState();
        const auto passing = runOn(t);
        const bool samePass = backupState() == beforePass;
        const auto before = readText(t.root() / pathFromUtf8("bk/" + relA));
        t.remove("bk/" + relC);
        const auto beforeFail = backupState();
        const auto failing = runOn(t);
        const bool sameFail = backupState() == beforeFail;
        const auto after = readText(t.root() / pathFromUtf8("bk/" + relA));
        c.expect("backup-read-only", passing.exit == kExitOk && failing.exit == kExitDefects && samePass && sameFail &&
                                         beforePass.size() >= 4 && before && after && *before == *after &&
                                         !fs::exists(t.root() / pathFromUtf8("bk/" + relC)));
    }
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(song_backup_guard, "song-backup-guard",
              "MG-1836: every song of an experiment song index under a worktree is in the backup (sha256) before cleanup",
              mg::repo_check::run, mg::repo_check::selfTest);
