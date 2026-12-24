// song-backup-guard (MG-1836, CTest repo_check.cleanup_requires_song_backup and governance.song_backup_guard_selftest).
// Before a worktree is removed, every experiment song listed in a song index under it (MG-3456:
// <entry>/songs/index.csv, rows `path,sha256,bytes`, path relative to the entry folder) must be in the backup
// (MG-1807: copies keep their relative paths) at the same path relative to the worktree root, with the listed size and
// SHA-256. cmake/worktree_cleanup.cmake runs this check and removes the worktree only when it exits 0.
//
//   mg_repo_check song-backup-guard --worktree DIR --backup DIR [--self-test]
//
// Output: "song backup guard: OK <n> songs in <m> indexes" (exit 0); one "MISSING <rel> absent" or
// "MISSING <rel> sha256 differs" line per song not confirmed, every one of them, then a summary line (exit 1);
// "REFUSED <reason>" lines (bad_args, holdout_path, missing_backup, overlap, malformed_index <rel>) (exit 2).
// A backed-up file that exists but cannot be read counts as absent. Each folder is decided on by its path before it is
// entered: a name containing "holdout" in any letter case and .git are never entered; links are not followed. A row
// whose path contains "holdout" or a `..` part makes its index malformed and is never opened. The backup is only read.
// Read-only, offline, no process start. Contract: specs/1836-mg-1836-song-workspace-operator-persist/contracts/cleanup.md.
#include <algorithm>
#include <iostream>
#include <system_error>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

bool hasHoldout(std::string_view s) { return asciiLower(s).find("holdout") != std::string::npos; }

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

Guard guard(const std::string& worktreeArg, const std::string& backupArg) {
    Guard g;
    auto refuse = [&](std::string reason) {
        g.exit = kExitError;
        g.lines.push_back("REFUSED " + reason);
        return g;
    };
    if (worktreeArg.empty() || backupArg.empty()) return refuse("bad_args (--worktree DIR --backup DIR are required)");
    // Decided on the given text and the resolved path, before anything under either folder is entered.
    if (hasHoldout(worktreeArg) || hasHoldout(backupArg)) return refuse("holdout_path");
    const fs::path wt = normal(pathFromUtf8(worktreeArg));
    const fs::path bk = normal(pathFromUtf8(backupArg));
    if (hasHoldout(utf8(wt)) || hasHoldout(utf8(bk))) return refuse("holdout_path");
    std::error_code ec;
    if (!fs::is_directory(wt, ec)) return refuse("bad_args (the worktree folder does not exist)");
    if (!fs::is_directory(bk, ec)) return refuse("missing_backup");
    if (within(wt, bk) || within(bk, wt)) return refuse("overlap");

    // Walk the worktree one folder at a time; each folder's name is decided on before it is entered.
    std::vector<Row> rows;
    std::vector<std::string> malformed;
    std::size_t indexes = 0;
    std::vector<fs::path> todo{wt};
    while (!todo.empty()) {
        const fs::path dir = todo.back();
        todo.pop_back();
        std::vector<fs::path> subdirs;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            const fs::directory_entry& e = *it;
            const std::string name = utf8(e.path().filename());
            std::error_code sec;
            if (e.is_symlink(sec)) continue;
            if (!e.is_directory(sec)) continue;
            if (name == ".git" || hasHoldout(name)) continue;
            subdirs.push_back(e.path());
        }
        if (ec) return refuse("bad_args (cannot list " + relPosix(wt, dir) + ")");
        std::sort(subdirs.begin(), subdirs.end());
        for (auto i = subdirs.rbegin(); i != subdirs.rend(); ++i) todo.push_back(*i);
        if (dir.filename() == "songs" && dir != wt) {
            const fs::path index = dir / "index.csv";
            if (fs::is_regular_file(index, ec)) {
                ++indexes;
                std::string entryRel = relPosix(wt, dir.parent_path());
                if (entryRel == ".") entryRel.clear();
                const std::string indexRel = relPosix(wt, index);
                const auto text = readText(index);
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
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.rel < b.rel; });
    std::size_t missing = 0;
    for (const auto& r : rows) {
        const fs::path target = bk / pathFromUtf8(r.rel);
        std::string reason;
        std::error_code fec;
        if (!fs::is_regular_file(target, fec)) {
            reason = "absent";
        } else if (fs::file_size(target, fec) != r.bytes || fec) {
            reason = fec ? "absent" : "sha256 differs";  // the size is the quick first test
        } else {
            const auto h = mg::sha256File(utf8(target));
            if (!h.ok()) reason = "absent";
            else if (h.value().first != r.sha256) reason = "sha256 differs";
        }
        if (!reason.empty()) {
            ++missing;
            g.lines.push_back("MISSING " + r.rel + " " + reason);
        }
    }
    if (missing > 0) {
        g.exit = kExitDefects;
        g.lines.push_back("song backup guard: " + std::to_string(missing) + " of " + std::to_string(rows.size()) +
                          " songs not confirmed in the backup; nothing may be removed");
        return g;
    }
    g.lines.push_back("song backup guard: OK " + std::to_string(rows.size()) + " songs in " + std::to_string(indexes) +
                      " indexes");
    return g;
}

int run(const Context& ctx) {
    const Guard g = guard(optionValue(ctx, "--worktree"), optionValue(ctx, "--backup"));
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
        c.expect("no-index", o.exit == kExitOk && o.contains("song backup guard: OK 0 songs in 0 indexes"));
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
    {
        // A folder named like the holdout is never entered: its unreadable index is not reported.
        TempTree t("song_backup_closed_folder");  // the temporary root itself must not hold the word
        setup(t, true);
        t.write("wt/out/r6-HOLDOUT/E9/songs/index.csv", "not an index\n");
        const auto o = runOn(t);
        c.expect("holdout-not-entered", o.exit == kExitOk && o.contains("song backup guard: OK 3 songs in 1 indexes") &&
                                            !o.contains("HOLDOUT"));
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
        // The backup is only read: its bytes are unchanged after a failing and a passing run.
        TempTree t("song_backup_readonly");
        setup(t, true);
        const auto before = readText(t.root() / pathFromUtf8("bk/" + relA));
        t.remove("bk/" + relC);
        runOn(t);
        const auto after = readText(t.root() / pathFromUtf8("bk/" + relA));
        c.expect("backup-read-only", before && after && *before == *after &&
                                         !fs::exists(t.root() / pathFromUtf8("bk/" + relC)));
    }
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(song_backup_guard, "song-backup-guard",
              "MG-1836: every song of an experiment song index under a worktree is in the backup (sha256) before cleanup",
              mg::repo_check::run, mg::repo_check::selfTest);
