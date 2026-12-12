// search (CTest governance.repo_search_selftest, MG-3448): plain-text search of the repository that never lists, opens
// or names a holdout location. Contract: specs/3448-mg-3448-holdout-pruned-search-helper/contracts/search.md.
//
//   mg_repo_check search (--text TEXT | --name PART) [--under FOLDER] [--ignore-case] [--root DIR]
//
// Prints `path:line:text` for a text match and `path` for a name match, sorted by path, then one summary line.
// Exit 0: the search ran, with or without matches. Exit 2: nothing was searched, or the request was refused.
// The exclusion is built in. There is no option that switches it off; do not add one.
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "checks/holdout_seal.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

// Left out at every level, and directly below the root, unless the start folder is inside them.
const std::set<std::string> kSkipAnywhere = {".git", "node_modules", "__pycache__"};
const std::set<std::string> kSkipAtRoot = {"build", "out", ".claude"};

struct Entry {
    std::string name;
    fs::file_type type = fs::file_type::none;
};

// The only two ways the search touches the disk below the root. The self-test replaces them to record every call.
struct Access {
    std::function<std::optional<std::vector<Entry>>(const fs::path&)> list;
    std::function<bool(const fs::path&, std::ifstream&)> open;
};

std::optional<std::vector<Entry>> listFolder(const fs::path& folder) {
    std::error_code ec;
    fs::directory_iterator it(folder, ec);
    if (ec) return std::nullopt;
    std::vector<Entry> entries;
    while (it != fs::directory_iterator()) {
        std::error_code typeError;  // symlink_status describes a link itself, so a link is never followed
        entries.push_back({utf8(it->path().filename()), it->symlink_status(typeError).type()});
        it.increment(ec);
        if (ec) return std::nullopt;
    }
    return entries;
}

bool openFile(const fs::path& file, std::ifstream& in) {
    in.open(file, std::ios::binary);
    return in.is_open();
}

bool isOutFolder(const std::string& name) { return asciiLower(name) == "out"; }

// The one rule for folder and file names. An extension does not hide a holdout name (holdout.json, holdout.json.bak).
// Below a folder named out, where run data lives, any name that contains the word is left out.
bool isHoldoutName(const std::string& name, bool belowOut) {
    const std::string lower = asciiLower(name);
    if (belowOut && lower.find("holdout") != std::string::npos) return true;
    const std::string base = lower.substr(0, lower.find('.'));
    return base == "holdout" || base == seal::kSharedHoldoutFolder || base == "midigenesis-holdout-backup";
}

struct Request {
    std::string text;  // what to look for
    bool byName = false;
    bool ignoreCase = false;
    std::string under = ".";
};

std::optional<Request> parseRequest(const std::vector<std::string>& args) {
    Request request;
    std::set<std::string> given;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& option = args[i];
        if (!given.insert(option).second) return std::nullopt;
        if (option == "--ignore-case") {
            request.ignoreCase = true;
            continue;
        }
        if (option != "--text" && option != "--name" && option != "--under") return std::nullopt;
        // An empty value is mostly an unset shell variable; a line break can never match a single line.
        if (i + 1 == args.size() || args[i + 1].empty() || args[i + 1].find('\n') != std::string::npos) return std::nullopt;
        (option == "--under" ? request.under : request.text) = args[++i];
    }
    if (given.count("--text") == given.count("--name")) return std::nullopt;
    request.byName = given.count("--name") != 0;
    return request;
}

std::vector<std::string> splitFolder(const std::string& folder) {
    std::vector<std::string> parts(1);
    for (const char c : folder) {
        if (c == '/' || c == '\\') parts.emplace_back();
        else parts.back().push_back(c);
    }
    std::erase_if(parts, [](const std::string& part) { return part.empty() || part == "."; });
    return parts;
}

struct Folder {
    fs::path path;
    std::string rel;  // "" for the root, otherwise ending in "/"
    bool belowOut = false;
};

bool pathHasHoldoutName(const fs::path& path, bool& belowOut) {
    bool below = false;
    for (const auto& part : path.relative_path()) {
        const std::string name = utf8(part);
        if (isHoldoutName(name, below)) return true;
        below = below || isOutFolder(name);
    }
    belowOut = belowOut || below;
    return false;
}

// Checks every name of the root's own path: first as given, then with links and Windows short names resolved.
bool rootIsHoldout(const fs::path& root, bool& belowOut) {
    if (pathHasHoldoutName(root, belowOut)) return true;
    std::error_code ec;
    return pathHasHoldoutName(fs::canonical(root, ec), belowOut);
}

// Goes from the root to the start folder one name at a time. Each name must be in its parent's listing, so a Windows
// short name or a link can never lead into another folder.
std::optional<Folder> findStart(const Access& access, Folder folder, const std::vector<std::string>& parts) {
    for (const auto& part : parts) {
        const auto entries = access.list(folder.path);
        if (!entries) return std::nullopt;
        const Entry* found = nullptr;
        for (const auto& entry : *entries) {
            if (entry.type != fs::file_type::directory || asciiLower(entry.name) != asciiLower(part)) continue;
            if (!found || entry.name == part) found = &entry;
        }
        if (!found) return std::nullopt;
        folder.path /= pathFromUtf8(found->name);
        folder.rel += found->name + "/";
        folder.belowOut = folder.belowOut || isOutFolder(found->name);
    }
    return folder;
}

class Search {
public:
    Search(const Request& request, const Access& access) : request_(request), access_(access), wanted_(fold(request.text)) {}

    void walk(const Folder& start) {
        std::vector<Folder> pending = {start};
        while (!pending.empty()) {
            const Folder folder = pending.back();
            pending.pop_back();
            const auto entries = access_.list(folder.path);
            if (!entries) {
                warnings_.push_back("cannot list folder " + (folder.rel.empty() ? std::string(".") : folder.rel));
                continue;
            }
            for (const auto& entry : *entries) {
                if (isHoldoutName(entry.name, folder.belowOut)) {
                    ++leftOut_;
                } else if (entry.type == fs::file_type::directory) {
                    if (kSkipAnywhere.count(entry.name) || (folder.rel.empty() && kSkipAtRoot.count(entry.name))) continue;
                    pending.push_back({folder.path / pathFromUtf8(entry.name), folder.rel + entry.name + "/",
                                       folder.belowOut || isOutFolder(entry.name)});
                } else if (entry.type == fs::file_type::regular) {
                    searchFile(folder, entry.name);
                } else {
                    ++skipped_;  // a link is not followed
                }
            }
        }
    }

    int report(const std::string& startName) {
        std::stable_sort(matches_.begin(), matches_.end(),
                         [](const Match& a, const Match& b) { return a.path < b.path; });
        std::sort(warnings_.begin(), warnings_.end());
        for (const auto& match : matches_) std::cout << match.path << match.rest << "\n";
        for (const auto& warning : warnings_) std::cout << "warning: " << warning << "\n";
        if (searched_ == 0) {
            std::cout << "nothing searched: " << startName << " holds no searchable file\n";
            return kExitError;
        }
        std::cout << matches_.size() << (matches_.size() == 1 ? " match in " : " matches in ") << searched_
                  << (searched_ == 1 ? " file (" : " files (") << skipped_ << " skipped, " << leftOut_
                  << (leftOut_ == 1 ? " holdout entry" : " holdout entries") << " left out)\n";
        return kExitOk;
    }

private:
    struct Match {
        std::string path;
        std::string rest;  // ":line:text", empty for a name match
    };

    std::string fold(const std::string& s) const { return request_.ignoreCase ? asciiLower(s) : s; }
    bool matches(const std::string& s) const { return fold(s).find(wanted_) != std::string::npos; }

    void searchFile(const Folder& folder, const std::string& name) {
        const std::string rel = folder.rel + name;
        if (request_.byName) {
            ++searched_;
            if (matches(name)) matches_.push_back({rel, ""});
            return;
        }
        std::ifstream in;
        if (!access_.open(folder.path / pathFromUtf8(name), in)) return unreadable(rel);
        std::array<char, 8192> head{};
        in.read(head.data(), static_cast<std::streamsize>(head.size()));
        if (in.bad()) return unreadable(rel);
        if (std::find(head.begin(), head.begin() + in.gcount(), '\0') != head.begin() + in.gcount()) {
            ++skipped_;  // a zero byte: binary
            return;
        }
        in.clear();
        in.seekg(0);
        std::string line;
        for (long number = 1; std::getline(in, line); ++number) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (matches(line)) matches_.push_back({rel, ":" + std::to_string(number) + ":" + line});
        }
        if (in.bad()) return unreadable(rel);
        ++searched_;
    }

    void unreadable(const std::string& rel) {
        ++skipped_;
        warnings_.push_back("cannot read " + rel);
    }

    const Request& request_;
    const Access& access_;
    std::string wanted_;
    std::vector<Match> matches_;
    std::vector<std::string> warnings_;
    std::size_t searched_ = 0, skipped_ = 0, leftOut_ = 0;
};

int search(const Context& ctx, const Access& access) {
    const auto request = parseRequest(ctx.args);
    if (!request) {
        std::cout << "usage: mg_repo_check search (--text TEXT | --name PART) [--under FOLDER] [--ignore-case] [--root DIR]\n"
                     "TEXT and PART are plain text on one line; --ignore-case covers the letters A to Z.\n";
        return kExitError;
    }
    const std::vector<std::string> parts = splitFolder(request->under);
    const bool absolute = request->under.front() == '/' || request->under.front() == '\\';
    if (absolute || std::any_of(parts.begin(), parts.end(), [](const std::string& part) {
            return part == ".." || part.find(':') != std::string::npos;
        })) {
        std::cout << "refused: start folder is outside the repository\n";
        return kExitError;
    }
    Folder root{ctx.root, "", false};
    bool refused = rootIsHoldout(ctx.root, root.belowOut);
    bool belowOut = root.belowOut;
    for (const auto& part : parts) {
        refused = refused || isHoldoutName(part, belowOut);
        belowOut = belowOut || isOutFolder(part);
    }
    if (refused) {
        std::cout << "refused: start folder is in a holdout location\n";
        return kExitError;
    }
    const auto start = findStart(access, root, parts);
    std::error_code ec;
    if (!start || !fs::is_directory(start->path, ec)) {
        std::cout << "nothing searched: no folder " << request->under << "\n";
        return kExitError;
    }
    Search job(*request, access);
    job.walk(*start);
    return job.report(request->under);
}

int run(const Context& ctx) { return search(ctx, Access{listFolder, openFile}); }

// ---- planted cases: temporary trees only, never a real holdout path ----

struct Planted {
    Outcome outcome;
    std::vector<std::string> touched;  // listed folders and opened files, relative to the root
};

// Runs a search and records every folder it lists and every file it opens. Opening `unreadable` fails.
Planted searchPlanted(const fs::path& root, std::vector<std::string> args, const std::string& unreadable = {}) {
    static Access recording;  // runCaptured takes a plain function, so the recorder is reached through this
    Planted planted;
    recording.list = [&](const fs::path& folder) {
        planted.touched.push_back(relPosix(root, folder));
        return listFolder(folder);
    };
    recording.open = [&](const fs::path& file, std::ifstream& in) {
        planted.touched.push_back(relPosix(root, file));
        return relPosix(root, file) != unreadable && openFile(file, in);
    };
    Context ctx;
    ctx.root = root;
    ctx.args = std::move(args);
    planted.outcome = runCaptured([](const Context& c) { return search(c, recording); }, ctx);
    recording = {};
    return planted;
}

void holdoutCases(Cases& c) {
    using Lines = std::vector<std::string>;
    TempTree t("search");
    const std::string sealed = seal::kSharedHoldoutFolder;
    const std::string fixture = std::string(seal::kHoldoutDir) + "e.txt";
    const std::string publicSpec = "specs/1-convert-holdout/g.txt";
    for (const std::string& file :
         {std::string("docs/a.txt"), std::string("docs/holdout/b.txt"), "out/" + sealed + "/c.txt",
          std::string("out/run-holdout-2/d.txt"), std::string("out/run-1/i.txt"), fixture, std::string("x/HOLDOUT/f.txt"),
          std::string("prompts/holdout.json"), std::string("prompts/Holdout.json.bak"), "y/" + sealed + ".zip", publicSpec,
          std::string(".claude/worktrees/w/out/run-holdout-3/j.txt"), std::string(".claude/worktrees/w/docs/k.txt")})
        t.write(file, "first line\nplanted needle\n");
    const auto untouched = [&](const Planted& p) {
        return std::all_of(p.touched.begin(), p.touched.end(), [](const std::string& path) {
            return asciiLower(path).find("holdout") == std::string::npos || path.rfind("specs/1-convert-holdout", 0) == 0;
        });
    };

    const auto byText = searchPlanted(t.root(), {"--text", "needle"});
    c.expect("text/only-outside-holdout",
             byText.outcome.exit == kExitOk &&
                 byText.outcome.lines == Lines{"docs/a.txt:2:planted needle", publicSpec + ":2:planted needle",
                                               "2 matches in 2 files (0 skipped, 6 holdout entries left out)"},
             "expected docs/a.txt, the public spec folder and 6 left-out entries");
    c.expect("text/holdout-never-touched", !byText.touched.empty() && untouched(byText), "a left-out path was listed or opened");

    const auto byName = searchPlanted(t.root(), {"--name", "t"});  // every planted name holds this letter
    c.expect("name/only-outside-holdout",
             byName.outcome.exit == kExitOk &&
                 byName.outcome.lines == Lines{"docs/a.txt", publicSpec,
                                               "2 matches in 2 files (0 skipped, 6 holdout entries left out)"},
             "expected docs/a.txt and the public spec folder");
    c.expect("name/holdout-never-touched", !byName.touched.empty() && untouched(byName), "a left-out path was listed or opened");

    const auto out = searchPlanted(t.root(), {"--text", "needle", "--under", "out"});
    c.expect("out/any-name-with-the-word",
             out.outcome.lines == Lines{"out/run-1/i.txt:2:planted needle",
                                        "1 match in 1 file (0 skipped, 2 holdout entries left out)"} &&
                 untouched(out),
             "below out every name containing the word must be left out");
    const auto worktree = searchPlanted(t.root(), {"--text", "needle", "--under", ".claude/worktrees"});
    c.expect("out/inside-a-worktree",
             worktree.outcome.lines == Lines{".claude/worktrees/w/docs/k.txt:2:planted needle",
                                             "1 match in 1 file (0 skipped, 1 holdout entry left out)"} &&
                 untouched(worktree),
             "the out folder of a worktree follows the same rule");

    for (const std::string under : {"docs/holdout", "docs/holdout/sub", "X\\holdout", "out/run-holdout-2", "docs/HoldOut"}) {
        const auto p = searchPlanted(t.root(), {"--text", "needle", "--under", under});
        c.expect("refused/" + under,
                 p.outcome.exit == kExitError && p.touched.empty() &&
                     p.outcome.lines == Lines{"refused: start folder is in a holdout location"},
                 "a start folder in a holdout location must be refused before anything is read");
    }
    for (const std::string under : {"../other", "docs/../..", "/docs", "\\docs", "C:/docs"}) {
        const auto p = searchPlanted(t.root(), {"--text", "needle", "--under", under});
        c.expect("refused/" + under,
                 p.outcome.exit == kExitError && p.touched.empty() &&
                     p.outcome.lines == Lines{"refused: start folder is outside the repository"},
                 "a start folder outside the repository must be refused before anything is read");
    }
    t.write("docs/holdout/repo/CMakePresets.json", "{}\n");
    const auto root = searchPlanted(t.root() / "docs" / "holdout" / "repo", {"--text", "needle"});
    c.expect("refused/root-inside-holdout",
             root.outcome.exit == kExitError && root.touched.empty() &&
                 root.outcome.lines == Lines{"refused: start folder is in a holdout location"},
             "a root below a holdout folder must be refused before anything is read");
}

void trustworthyResultCases(Cases& c) {
    using Lines = std::vector<std::string>;
    TempTree t("search");
    t.write("src/sub/h.txt", "one\r\nA Needle here\r\n");
    t.write("src/sub/other.txt", "nothing\n");
    for (const std::string under : {"src", "src/sub", "SRC/sub", "src\\sub\\", "."}) {
        const auto p = searchPlanted(t.root(), {"--text", "Needle", "--under", under});
        c.expect("start-folder/" + under,
                 p.outcome.exit == kExitOk &&
                     p.outcome.lines == Lines{"src/sub/h.txt:2:A Needle here",
                                              "1 match in 2 files (0 skipped, 0 holdout entries left out)"},
                 "the same file must be found from every start folder above it");
    }
    const auto none = searchPlanted(t.root(), {"--text", "needle"});
    c.expect("no-match/counts-files",
             none.outcome.exit == kExitOk &&
                 none.outcome.lines == Lines{"0 matches in 2 files (0 skipped, 0 holdout entries left out)"},
             "no match must name the number of files searched");
    const auto folded = searchPlanted(t.root(), {"--text", "needle", "--ignore-case"});
    c.expect("ignore-case", folded.outcome.contains("src/sub/h.txt:2:A Needle here"), "letter case was not ignored");

    std::error_code ec;
    fs::create_directories(t.root() / "empty", ec);
    const auto missing = searchPlanted(t.root(), {"--text", "x", "--under", "src/gone"});
    c.expect("missing-folder",
             missing.outcome.exit == kExitError && missing.outcome.lines == Lines{"nothing searched: no folder src/gone"},
             "a missing start folder must not read as no match");
    const auto missingRoot = searchPlanted(t.root() / "gone", {"--text", "x"});
    c.expect("missing-root", missingRoot.outcome.exit == kExitError && missingRoot.outcome.contains("nothing searched"),
             "a missing root must not read as no match");
    const auto empty = searchPlanted(t.root(), {"--text", "x", "--under", "empty"});
    c.expect("empty-folder",
             empty.outcome.exit == kExitError &&
                 empty.outcome.lines == Lines{"nothing searched: empty holds no searchable file"},
             "an empty start folder must not read as no match");

    const std::vector<std::vector<std::string>> badRequests = {
        {}, {"--text"}, {"--text", ""}, {"--text", "a\nb"}, {"--text", "a", "--name", "b"}, {"--text", "a", "--under", ""},
        {"--text", "a", "--text", "b"}, {"--text", "a", "--include-holdout"}};
    for (const auto& args : badRequests) {
        const auto p = searchPlanted(t.root(), args);
        c.expect("usage/" + std::to_string(&args - badRequests.data()),
                 p.outcome.exit == kExitError && p.touched.empty() && p.outcome.contains("usage: mg_repo_check search"),
                 "a wrong request must print the usage and read nothing");
    }

    t.write("src/sub/picture.bin", std::string("Needle\0Needle\n", 14));
    const auto binary = searchPlanted(t.root(), {"--text", "Needle"});
    c.expect("binary/not-searched",
             binary.outcome.lines == Lines{"src/sub/h.txt:2:A Needle here",
                                           "1 match in 2 files (1 skipped, 0 holdout entries left out)"},
             "a binary file must be counted as skipped");
    const auto binaryName = searchPlanted(t.root(), {"--name", "picture"});
    c.expect("binary/found-by-name", binaryName.outcome.contains("src/sub/picture.bin"), "a binary file's name must match");

    const auto unreadable = searchPlanted(t.root(), {"--text", "Needle"}, "src/sub/other.txt");
    c.expect("unreadable-file",
             unreadable.outcome.exit == kExitOk &&
                 unreadable.outcome.lines == Lines{"src/sub/h.txt:2:A Needle here", "warning: cannot read src/sub/other.txt",
                                                   "1 match in 1 file (2 skipped, 0 holdout entries left out)"},
             "a file that cannot be opened must give a warning and the search must go on");

    TempTree elsewhere("search_link");
    elsewhere.write("linked.txt", "Needle\n");
    fs::create_directory_symlink(elsewhere.root(), t.root() / "src" / "link", ec);
    if (ec) {
        std::cout << "search self-test: note: this host cannot create a folder link; link case left out\n";
        return;
    }
    const auto link = searchPlanted(t.root(), {"--text", "Needle"});
    c.expect("link/not-followed",
             !link.outcome.contains("linked.txt") && link.outcome.contains("(2 skipped, 0 holdout entries left out)"),
             "a link to a folder must not be followed");
    const auto startLink = searchPlanted(t.root(), {"--text", "Needle", "--under", "src/link"});
    c.expect("link/not-a-start-folder",
             startLink.outcome.exit == kExitError && startLink.outcome.contains("nothing searched: no folder src/link"),
             "a link must not be accepted as the start folder");
    fs::remove(t.root() / "src" / "link", ec);
}

void selfTest(Cases& c, const Context&) {
    holdoutCases(c);
    trustworthyResultCases(c);
}

MG_REPO_CHECK(repo_search, "search", "plain-text repository search that always leaves out holdout locations", run, selfTest);

}  // namespace
}  // namespace mg::repo_check
