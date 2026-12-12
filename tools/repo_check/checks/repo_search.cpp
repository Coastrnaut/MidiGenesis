// search (CTest governance.repo_search_selftest, MG-3448): plain-text search of the files git tracks, which never opens
// or names a holdout path or an API key file. Contract: specs/3448-mg-3448-safe-search/contracts/search.md.
//
//   mg_repo_check search (PATTERN | --text TEXT | --name PART) [--under FOLDER] [--ignore-case] [--root DIR]
//
// Prints `path:line:text` for a text match and `path` for a name match, sorted by path, then what was searched and what
// was not. Exit 0: matches. Exit 1: no match. Exit 2: nothing was searched, or the request was refused.
// The file list always comes from git, and both name rules are built in. There is no option that switches them off; do
// not add one: key files and sealed files lie in the same folders as everything else.
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "checks/holdout_seal.h"
#include "ledger/process.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr int kExitNoMatch = kExitDefects;  // 1, as MG-1851 asks

// The first commit of this repository: a folder is a checkout of it when this commit is in its history.
constexpr const char* kFirstCommit = "e4522170928d5e0a32b6384a4b9531e953d2eb0b";

// Public source files whose name contains the sealed word. Exact paths only; keep this list short.
const std::set<std::string> kPublicExceptions = {"src/analysis/corpus_holdout.cpp", "tools/repo_check/checks/holdout_seal.h",
                                                 "tools/repo_check/checks/holdout_sealed.cpp"};

// The key-file names of .gitignore; a leading * stands for any beginning. The self-test compares the two lists.
const std::vector<std::string> kKeyFileNames = {"claude-api.txt", "*.keys.txt", "*-api-keys.txt", "openalex_key"};
constexpr const char* kKeyFileHeading = "# Local API key files";

std::vector<std::string> splitPath(const std::string& path) {
    std::vector<std::string> parts(1);
    for (const char c : path) {
        if (c == '/' || c == '\\') parts.emplace_back();
        else parts.back().push_back(c);
    }
    std::erase_if(parts, [](const std::string& part) { return part.empty() || part == "."; });
    return parts;
}

// Capitals and signs between the letters make no difference: Hold-Out and hold_out count too.
bool isHoldoutName(const std::string& name) {
    std::string letters = asciiLower(name);
    std::erase_if(letters, [](char c) { return (c < 'a' || c > 'z') && (c < '0' || c > '9'); });
    return letters.find("holdout") != std::string::npos;
}

bool isKeyFileName(const std::string& name) {
    const std::string lower = asciiLower(name);
    return std::any_of(kKeyFileNames.begin(), kKeyFileNames.end(), [&](const std::string& known) {
        return known.front() == '*' ? lower.ends_with(known.substr(1)) : lower == known;
    });
}

bool anyPart(const std::string& path, bool (*rule)(const std::string&)) {
    const auto parts = splitPath(path);
    return std::any_of(parts.begin(), parts.end(), rule);
}

bool isHoldoutPath(const std::string& path) { return !kPublicExceptions.count(path) && anyPart(path, isHoldoutName); }

// Everything the search does outside its own memory, apart from resolving the root. The self-test replaces these to
// record every call.
struct Access {
    std::function<bool(const fs::path& root)> isCheckout;
    std::function<std::optional<std::set<std::string>>(const fs::path& root)> trackedFiles;
    enum class Opened { yes, notAFile, failed };
    std::function<Opened(const fs::path& root, const std::string& rel, std::ifstream& in)> open;
};

bool isCheckoutWith(const fs::path& root, const std::string& firstCommit) {
    const auto prefix = mgledger::runGit(root, {"rev-parse", "--show-prefix"});  // empty in the top folder only
    return prefix.rc == 0 && trim(prefix.out).empty() &&
           mgledger::runGit(root, {"merge-base", "--is-ancestor", firstCommit, "HEAD"}).rc == 0;
}

std::optional<std::set<std::string>> trackedFiles(const fs::path& root) {
    const auto listed = mgledger::runGit(root, {"ls-files", "-z"});  // no path pattern: one could silently match nothing
    if (listed.rc != 0) return std::nullopt;
    std::set<std::string> files;
    std::string path;
    for (const char c : listed.out) {
        if (c != '\0') {
            path.push_back(c);
            continue;
        }
        files.insert(path);
        path.clear();
    }
    return files;
}

// A link on disk, or a file behind one, is not opened: it could lead to a file that is not tracked.
Access::Opened openTracked(const fs::path& root, const std::string& rel, std::ifstream& in) {
    const auto parts = splitPath(rel);
    // On Linux and macOS a backslash can be part of a file name; split there, such a name could lead out of the checkout.
    if (rel.find('\\') != std::string::npos || std::find(parts.begin(), parts.end(), "..") != parts.end())
        return Access::Opened::notAFile;
    fs::path path = root;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        path /= pathFromUtf8(parts[i]);
        std::error_code ec;
        const auto wanted = i + 1 == parts.size() ? fs::file_type::regular : fs::file_type::directory;
        if (fs::symlink_status(path, ec).type() != wanted) return Access::Opened::notAFile;
    }
    in.open(path, std::ios::binary);
    return in.is_open() ? Access::Opened::yes : Access::Opened::failed;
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
        const bool pattern = !args[i].starts_with("-");
        const std::string option = pattern ? "--text" : args[i];
        if (!given.insert(option).second) return std::nullopt;
        if (option == "--ignore-case") {
            request.ignoreCase = true;
            continue;
        }
        if (option != "--text" && option != "--name" && option != "--under") return std::nullopt;
        if (!pattern && ++i == args.size()) return std::nullopt;
        // An empty value is mostly an unset shell variable; a line break can never match a single line.
        if (args[i].empty() || args[i].find('\n') != std::string::npos) return std::nullopt;
        (option == "--under" ? request.under : request.text) = args[i];
    }
    if (given.count("--text") == given.count("--name")) return std::nullopt;
    request.byName = given.count("--name") != 0;
    return request;
}

std::string counted(std::size_t n, const std::string& one, const std::string& many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

class Search {
public:
    Search(const Request& request, const Access& access, const fs::path& root)
        : request_(request), access_(access), root_(root), wanted_(fold(request.text)) {}

    // Searches the listed files below the start folder. The start folder is compared without regard to letter case.
    void walk(const std::set<std::string>& files) {
        std::string start;
        for (const auto& part : splitPath(request_.under)) start += asciiLower(part) + "/";
        for (const auto& rel : files) {
            if (!asciiLower(rel).starts_with(start)) continue;
            if (isHoldoutPath(rel)) ++holdout_;
            else if (anyPart(rel, isKeyFileName)) ++keyFiles_;
            else if (request_.byName) searchName(rel);
            else searchText(rel);
        }
    }

    int report() const {
        for (const auto& match : matches_) std::cout << match << "\n";
        for (const auto& warning : warnings_) std::cout << "warning: " << warning << "\n";
        if (!folders_.empty())
            std::cout << "note: " << counted(folders_.size(), "folder name also contains", "folder names also contain")
                      << " this; --name looks at file names only\n";
        const std::string files = " in " + counted(searched_, "file", "files");
        if (searched_ == 0) std::cout << "nothing searched: no searchable tracked file below " << request_.under << "\n";
        else if (matches_.empty()) std::cout << "no match" << files << "\n";
        else std::cout << counted(matches_.size(), "match", "matches") << files << "\n";
        std::cout << "not searched: untracked and ignored files; " << counted(skipped_, "tracked file", "tracked files")
                  << " skipped (binary, link, missing or unreadable); " << counted(holdout_, "holdout path", "holdout paths")
                  << "; " << counted(keyFiles_, "key file", "key files") << "\n";
        if (searched_ == 0) return kExitError;
        return matches_.empty() ? kExitNoMatch : kExitOk;
    }

private:
    std::string fold(const std::string& s) const { return request_.ignoreCase ? asciiLower(s) : s; }
    bool matches(const std::string& s) const { return fold(s).find(wanted_) != std::string::npos; }

    void searchName(const std::string& rel) {
        ++searched_;
        const auto parts = splitPath(rel);
        if (matches(parts.back())) matches_.push_back(rel);
        std::string folder;
        for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
            folder += parts[i] + "/";
            if (matches(parts[i])) folders_.insert(folder);
        }
    }

    void searchText(const std::string& rel) {
        std::ifstream in;
        const auto opened = access_.open(root_, rel, in);
        if (opened == Access::Opened::failed) return unreadable(rel);
        std::array<char, 8192> head{};
        if (opened == Access::Opened::yes) in.read(head.data(), static_cast<std::streamsize>(head.size()));
        if (in.bad()) return unreadable(rel);
        const auto headEnd = head.begin() + in.gcount();
        if (opened == Access::Opened::notAFile || std::find(head.begin(), headEnd, '\0') != headEnd) {
            ++skipped_;  // a link, a missing file, or binary (a zero byte)
            return;
        }
        in.clear();
        in.seekg(0);
        std::string line;
        for (long number = 1; std::getline(in, line); ++number) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (matches(line)) matches_.push_back(rel + ":" + std::to_string(number) + ":" + line);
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
    const fs::path& root_;
    std::string wanted_;
    std::vector<std::string> matches_, warnings_;
    std::set<std::string> folders_;  // folders whose own name contains the name searched for
    std::size_t searched_ = 0, skipped_ = 0, holdout_ = 0, keyFiles_ = 0;
};

int refuse(const std::string& reason) {
    std::cout << "refused: " << reason << "\n";
    return kExitError;
}

int search(const Context& ctx, const Access& access) {
    if (ctx.files) return refuse("the file list always comes from git");
    const auto request = parseRequest(ctx.args);
    if (!request) {
        std::cout << "usage: mg_repo_check search (PATTERN | --text TEXT | --name PART) [--under FOLDER] [--ignore-case] "
                     "[--root DIR]\nPATTERN, TEXT and PART are plain text on one line; use --text when the text starts with "
                     "a dash. --ignore-case covers the letters A to Z.\n";
        return kExitError;
    }
    if (request->byName && request->text.find_first_of("/\\") != std::string::npos)
        return refuse("--name takes a file name; give the folder with --under");
    const auto parts = splitPath(request->under);
    if (request->under.front() == '/' || request->under.front() == '\\' ||
        std::any_of(parts.begin(), parts.end(),
                    [](const std::string& part) { return part == ".." || part.find(':') != std::string::npos; }))
        return refuse("the start folder is outside the repository");
    // The root's own path counts too: first as given, then with links and Windows short names resolved.
    const std::string sealed = "the root or the start folder is in a holdout location";
    if (anyPart(request->under, isHoldoutName) || anyPart(utf8(ctx.root), isHoldoutName)) return refuse(sealed);
    std::error_code ec;
    const fs::path root = fs::canonical(ctx.root, ec);
    if (ec) return refuse("the root folder cannot be resolved");
    if (anyPart(utf8(root), isHoldoutName)) return refuse(sealed);
    if (!access.isCheckout(root)) return refuse("the root is not the top folder of a full checkout of this repository");
    const auto files = access.trackedFiles(root);
    if (!files) {
        std::cout << "nothing searched: git did not list the tracked files\n";
        return kExitError;
    }
    Search job(*request, access, root);
    job.walk(*files);
    return job.report();
}

int run(const Context& ctx) {
    return search(ctx, Access{[](const fs::path& root) { return isCheckoutWith(root, kFirstCommit); }, trackedFiles, openTracked});
}

// ---- planted cases: temporary trees with made-up content only, never a real holdout path or key file ----

using Lines = std::vector<std::string>;

struct Planted {
    Outcome outcome;
    Lines touched;  // "git" for every question to git, and every file asked to be opened
};

std::string notSearched(int skipped, int holdout, int keyFiles) {
    const auto count = [](int n, const std::string& one, const std::string& many) {
        return std::to_string(n) + (n == 1 ? one : many);
    };
    return "not searched: untracked and ignored files; " + count(skipped, " tracked file", " tracked files") +
           " skipped (binary, link, missing or unreadable); " + count(holdout, " holdout path", " holdout paths") + "; " +
           count(keyFiles, " key file", " key files");
}

// A planted tree with its own list of tracked files; add() writes a file that is tracked, write() one that is not.
class Tree {
public:
    Tree() : tree_("search") {}
    const fs::path& root() const { return tree_.root(); }
    void write(const std::string& rel, const std::string& text) const { tree_.write(rel, text); }
    void add(const std::string& rel, const std::string& text) {
        write(rel, text);
        tracked.insert(rel);
    }

    Planted search(std::vector<std::string> args) const { return searchAt(root(), std::move(args)); }

    Planted searchAt(const fs::path& folder, std::vector<std::string> args, bool ownList = false) const {
        static Access recording;  // runCaptured takes a plain function, so the recorder is reached through this
        Planted planted;
        recording.isCheckout = [&](const fs::path&) {
            planted.touched.push_back("git");
            return checkout;
        };
        recording.trackedFiles = [&](const fs::path&) {
            planted.touched.push_back("git");
            return gitFails ? std::nullopt : std::optional(tracked);
        };
        recording.open = [&](const fs::path& from, const std::string& rel, std::ifstream& in) {
            planted.touched.push_back(rel);
            return rel == unreadable ? Access::Opened::failed : openTracked(from, rel, in);
        };
        Context ctx;
        ctx.root = folder;
        ctx.args = std::move(args);
        if (ownList) ctx.files = folder / "list.txt";
        planted.outcome = runCaptured([](const Context& c) { return mg::repo_check::search(c, recording); }, ctx);
        recording = {};
        return planted;
    }

    std::set<std::string> tracked;
    std::string unreadable;
    bool checkout = true;
    bool gitFails = false;

private:
    TempTree tree_;
};

void expectResult(Cases& c, const std::string& name, const Planted& p, int exit, const Lines& lines, const std::string& reason) {
    c.expect(name, p.outcome.exit == exit && p.outcome.lines == lines, reason);
}

void expectRefused(Cases& c, const std::string& name, const Planted& p, const std::string& reason) {
    c.expect("refused/" + name,
             p.outcome.exit == kExitError && p.touched.empty() && p.outcome.lines == Lines{"refused: " + reason},
             "must be refused before git is asked and before any file is opened: " + reason);
}

const std::string kSealedRefusal = "the root or the start folder is in a holdout location";
const std::string kOutsideRefusal = "the start folder is outside the repository";

void leftOutCases(Cases& c) {
    Tree t;
    const std::string sealed = seal::kSharedHoldoutFolder;
    const std::string text = "first line\nplanted needle\n";
    const std::vector<std::string> holdout = {
        "docs/holdout/b.txt", "docs/HoldOut/sub/c.txt", "out/" + sealed + "/d.txt", "out/" + sealed + "-copy/e.txt",
        "my-" + sealed + "/f.txt", std::string(seal::kHoldoutDir) + "g.txt", "prompts/holdout.json", "prompts/old_holdouts.txt",
        "x/Hold-Out/h.txt", "x/hold_out.txt", "x/hold out/i.txt", "specs/1-convert-holdout/j.txt"};
    const std::vector<std::string> keys = {"made-up.keys.txt", "sub/made-up-API-keys.txt", "openalex_key", "sub/Claude-API.txt"};
    t.add("docs/a.txt", text);
    for (const auto& file : holdout) t.add(file, text);
    for (const auto& file : keys) t.add(file, text);
    t.write("docs/untracked.txt", text);
    t.write("ignored.keys.txt", text);
    const std::string left = notSearched(0, static_cast<int>(holdout.size()), static_cast<int>(keys.size()));

    const auto byText = t.search({"needle"});
    expectResult(c, "text/only-the-public-file", byText, kExitOk, {"docs/a.txt:2:planted needle", "1 match in 1 file", left},
                 "only docs/a.txt may be found; everything else is untracked, a holdout path or a key file");
    c.expect("text/nothing-else-opened", byText.touched == Lines{"git", "git", "docs/a.txt"}, "a left-out file was opened");
    const auto byName = t.search({"--name", "t"});  // every planted name holds this letter or is a key file
    expectResult(c, "name/only-the-public-file", byName, kExitOk, {"docs/a.txt", "1 match in 1 file", left},
                 "a left-out or untracked name was printed");
    c.expect("name/nothing-opened", byName.touched == Lines{"git", "git"}, "a name search must not open files");
    const auto onlyLeftOut = t.search({"needle", "--under", "x"});
    expectResult(c, "start-folder/only-left-out-files", onlyLeftOut, kExitError,
                 {"nothing searched: no searchable tracked file below x", notSearched(0, 3, 0)},
                 "a folder with left-out files only must not read as no match");

    for (const auto& file : kPublicExceptions) t.add(file, text);
    const auto exceptions = t.search({"needle"});
    for (const auto& file : kPublicExceptions)
        c.expect("exception/" + file, exceptions.outcome.contains(file + ":2:planted needle"), "a listed public file must be searched");
    c.expect("exception/exact-path", isHoldoutPath("copy/" + *kPublicExceptions.begin()), "an exception holds for its exact path only");

    Tree odd;
    odd.add("docs/a.txt", "nothing\n");
    odd.write("secret.txt", text);  // not tracked; the tracked names below would lead to it
    odd.tracked.insert({"docs\\..\\secret.txt", "docs/../secret.txt"});
    expectResult(c, "text/names-that-lead-elsewhere", odd.search({"needle"}), kExitNoMatch,
                 {"no match in 1 file", notSearched(2, 0, 0)}, "a name with a backslash or .. must not be followed");

    for (const std::string under : {"docs/holdout", "docs/holdout/sub", "X\\Hold-Out", "docs/HoldOut", "a-holdout-b"})
        expectRefused(c, under, t.search({"needle", "--under", under}), kSealedRefusal);
    for (const std::string under : {"../other", "docs/../..", "/docs", "\\docs", "C:/docs"})
        expectRefused(c, under, t.search({"needle", "--under", under}), kOutsideRefusal);
    expectRefused(c, "root-inside-holdout", t.searchAt(t.root() / "docs" / "holdout", {"needle"}), kSealedRefusal);
    expectRefused(c, "missing-root", t.searchAt(t.root() / "gone", {"needle"}), "the root folder cannot be resolved");
    expectRefused(c, "own-file-list", t.searchAt(t.root(), {"needle"}, true), "the file list always comes from git");
    expectRefused(c, "name-with-folder", t.search({"--name", "docs/a"}), "--name takes a file name; give the folder with --under");
    expectRefused(c, "name-with-backslash", t.search({"--name", "docs\\a"}), "--name takes a file name; give the folder with --under");
}

void trustworthyResultCases(Cases& c) {
    Tree t;
    t.add("src/sub/h.txt", "one\r\nA Needle --here\r\n");
    t.add("src/sub/other.txt", "nothing\n");
    const std::string match = "src/sub/h.txt:2:A Needle --here";
    for (const std::string under : {"src", "src/sub", "SRC/sub", "src\\sub\\", "."})
        expectResult(c, "start-folder/" + under, t.search({"Needle", "--under", under}), kExitOk,
                     {match, "1 match in 2 files", notSearched(0, 0, 0)}, "the file must be found from every folder above it");
    expectResult(c, "no-match", t.search({"needle"}), kExitNoMatch, {"no match in 2 files", notSearched(0, 0, 0)},
                 "no match must say so, name the number of files searched and exit 1");
    c.expect("ignore-case", t.search({"needle", "--ignore-case"}).outcome.contains(match), "letter case was not ignored");
    c.expect("text-option", t.search({"--text", "--here"}).outcome.contains(match), "--text must take a text that starts with a dash");
    for (const std::string under : {"src/gone", "src/su"})
        expectResult(c, "missing-folder/" + under, t.search({"x", "--under", under}), kExitError,
                     {"nothing searched: no searchable tracked file below " + under, notSearched(0, 0, 0)},
                     "a folder without tracked files must not read as no match");
    expectResult(c, "name/folder-only", t.search({"--name", "sub"}), kExitNoMatch,
                 {"note: 1 folder name also contains this; --name looks at file names only", "no match in 2 files", notSearched(0, 0, 0)},
                 "a name that only a folder has must be explained");

    const std::vector<std::vector<std::string>> badRequests = {
        {}, {"--text"}, {"--text", ""}, {""}, {"a\nb"}, {"a", "b"}, {"a", "--name", "b"}, {"a", "--under", ""},
        {"--text", "a", "--text", "b"}, {"a", "--include-holdout"}, {"a", "--untracked"}};
    for (std::size_t i = 0; i < badRequests.size(); ++i) {
        const auto p = t.search(badRequests[i]);
        c.expect("usage/" + std::to_string(i),
                 p.outcome.exit == kExitError && p.touched.empty() && p.outcome.contains("usage: mg_repo_check search"),
                 "a wrong request must print the usage and read nothing");
    }

    t.add("src/sub/picture.bin", std::string("Needle\0Needle\n", 14));
    t.tracked.insert("src/sub/deleted.txt");
    expectResult(c, "binary-and-missing/skipped", t.search({"Needle"}), kExitOk,
                 {match, "1 match in 2 files", notSearched(2, 0, 0)}, "a binary and a missing file must be counted as skipped");
    c.expect("binary/found-by-name", t.search({"--name", "picture"}).outcome.contains("src/sub/picture.bin"),
             "a binary file's name must match");
    t.unreadable = "src/sub/other.txt";
    expectResult(c, "unreadable-file", t.search({"Needle"}), kExitOk,
                 {match, "warning: cannot read src/sub/other.txt", "1 match in 1 file", notSearched(3, 0, 0)},
                 "a file that cannot be opened must give a warning and the search must go on");
    t.unreadable.clear();

    t.checkout = false;
    const auto foreign = t.search({"Needle"});
    expectResult(c, "foreign-root", foreign, kExitError,
                 {"refused: the root is not the top folder of a full checkout of this repository"}, "another folder must be refused");
    c.expect("foreign-root/not-listed", foreign.touched == Lines{"git"}, "the files of another folder must not be listed");
    t.checkout = true;
    t.gitFails = true;
    expectResult(c, "git-fails", t.search({"Needle"}), kExitError, {"nothing searched: git did not list the tracked files"},
                 "without git's list nothing may be searched");
    t.gitFails = false;

    const TempTree elsewhere("search_link");
    elsewhere.write("linked.txt", "Needle\n");
    std::error_code ec;
    fs::create_directory_symlink(elsewhere.root(), t.root() / "src" / "link", ec);
    if (ec) {
        std::cout << "search self-test: note: this host cannot create a folder link; link case left out\n";
        return;
    }
    t.tracked.insert("src/link/linked.txt");
    expectResult(c, "link/not-followed", t.search({"Needle"}), kExitOk, {match, "1 match in 2 files", notSearched(3, 0, 0)},
                 "a file behind a link must not be opened");
    fs::remove(t.root() / "src" / "link", ec);
}

// The real git functions on a temporary repository: an ignored file is not listed, and a key file that was added by force
// is listed by git but never opened.
void realGitCases(Cases& c) {
    Tree t;
    const auto git = [&](const std::vector<std::string>& args) { return mgledger::runGit(t.root(), args); };
    t.write(".gitignore", "*.keys.txt\n");
    t.write("docs/a.txt", "planted needle\n");
    t.write("made-up.keys.txt", "planted needle\n");
    t.write("untracked.txt", "planted needle\n");
    const bool ready = git({"init", "-q"}).rc == 0 && git({"add", ".gitignore", "docs/a.txt"}).rc == 0 &&
                       git({"-c", "user.name=planted", "-c", "user.email=planted@example.invalid", "-c", "commit.gpgsign=false",
                            "commit", "-q", "-m", "planted"}).rc == 0;
    c.expect("git/planted-repository", ready, "git could not create the planted repository");
    const std::string first = trim(git({"rev-parse", "HEAD"}).out);
    c.expect("git/own-checkout", isCheckoutWith(t.root(), first), "the top folder of the checkout must be accepted");
    c.expect("git/subfolder", !isCheckoutWith(t.root() / "docs", first), "a folder inside a checkout is not its top folder");
    c.expect("git/other-repository", !isCheckoutWith(t.root(), kFirstCommit), "another repository must be refused");
    c.expect("git/tracked-only", trackedFiles(t.root()) == std::set<std::string>{".gitignore", "docs/a.txt"},
             "ignored and untracked files must not be listed");
    c.expect("git/key-added-by-force", git({"add", "-f", "made-up.keys.txt"}).rc == 0, "the planted key file could not be added");
    t.tracked = trackedFiles(t.root()).value_or(std::set<std::string>{});
    const auto p = t.search({"needle"});
    expectResult(c, "git/tracked-key-left-out", p, kExitOk,
                 {"docs/a.txt:1:planted needle", "1 match in 2 files", notSearched(0, 0, 1)}, "a tracked key file must be left out");
    c.expect("git/tracked-key-not-opened", p.touched == Lines{"git", "git", ".gitignore", "docs/a.txt"}, "the key file was opened");
    // git writes its objects read-only, and Windows does not delete read-only files.
    std::error_code ec;
    for (fs::recursive_directory_iterator it(t.root(), ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code ignored;
        fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, ignored);
    }
}

// Every name below the heading in .gitignore must be known here, so a new kind of key file cannot be forgotten.
void keyFileListCase(Cases& c, const Context& ctx) {
    bool inBlock = false;
    std::size_t found = 0;
    for (const auto& line : splitLines(readText(ctx.root / ".gitignore").value_or(""))) {
        if (line.starts_with(kKeyFileHeading)) {
            inBlock = true;
        } else if (trim(line).empty()) {
            inBlock = false;
        } else if (inBlock && line.front() != '#') {
            ++found;
            c.expect("key-files/" + line, std::count(kKeyFileNames.begin(), kKeyFileNames.end(), line) == 1,
                     ".gitignore names a key file that the search does not leave out");
        }
    }
    c.expect("key-files/complete", found == kKeyFileNames.size(), "the key-file block of .gitignore and the list here differ");
}

void selfTest(Cases& c, const Context& ctx) {
    leftOutCases(c);
    trustworthyResultCases(c);
    realGitCases(c);
    keyFileListCase(c, ctx);
}

MG_REPO_CHECK(repo_search, "search", "plain-text search of the tracked files that leaves out holdout paths and key files", run, selfTest);

}  // namespace
}  // namespace mg::repo_check
