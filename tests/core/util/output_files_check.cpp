// MG-4754, MG-4755, MG-4759: output_files.h. An output that is an input is found under another case, a relative path, a
// short name, a hard link and a symbolic link (what this system cannot make is printed as skipped). A set of files is
// written whole; a failure at any file leaves every old byte, no new file and no working file; when putting back fails
// the message says what each file holds and the kept copy holds the earlier content.
//   output_files_check <work>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <string>
#include <system_error>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "mg_test_main.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"

namespace {

namespace fs = std::filesystem;
using mg::platform::SaveStep;
int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::cerr << "FAIL: " << what << "\n";
}

void put(const fs::path& p, const std::string& bytes) { std::ofstream(p, std::ios::binary | std::ios::trunc) << bytes; }
std::string get(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
std::string text(const fs::path& p) { return mg::pathToUtf8(p); }

fs::path fresh(const fs::path& work, const std::string& name) {
    std::error_code ec;
    fs::remove_all(work / name, ec);
    fs::create_directories(work / name);
    return work / name;
}
std::set<std::string> names(const fs::path& dir) {
    std::set<std::string> all;
    for (const auto& e : fs::directory_iterator(dir)) all.insert(text(e.path().filename()));
    return all;
}

void namesCase(const fs::path& dir) {
    const fs::path in = dir / "a song with a long name.mid";
    put(in, "input");
    const auto clash = [&](const fs::path& out) { return mg::outputClash({{"--out", text(out)}}, {{"the input file", text(in)}}); };
    expect(clash(in) == "--out is the input file: " + text(in) + "; nothing was written", "the same name: " + clash(in));
    expect(!clash(fs::relative(in)).empty(), "a relative path");
    expect(!clash(dir / "." / in.filename()).empty(), "a ./ in the path");
    expect(clash(dir / "other.mid").empty(), "a new file is no clash");
    put(dir / "older.mid", "input");
    expect(clash(dir / "older.mid").empty(), "an unrelated older file with the same bytes is no clash");
    expect(mg::outputClash({{"--out", ""}}, {{"the input file", ""}}).empty(), "names that were not given are skipped");

    std::string upper = text(in.filename());
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    // Where case matters, the upper case name is another file and does not exist.
    if (fs::exists(dir / upper)) expect(!clash(dir / upper).empty(), "another case");
    else expect(clash(dir / upper).empty(), "another case is another file here");

    std::error_code ec;
    fs::create_hard_link(in, dir / "hard.mid", ec);
    if (ec) std::cout << "skipped: hard link (" << ec.message() << ")\n";
    else expect(!clash(dir / "hard.mid").empty(), "a hard link");
    fs::create_symlink(in, dir / "soft.mid", ec);
    if (ec) std::cout << "skipped: symbolic link (" << ec.message() << ")\n";
    else expect(!clash(dir / "soft.mid").empty(), "a symbolic link");
#ifdef _WIN32
    wchar_t shortName[MAX_PATH] = {};
    const DWORD n = GetShortPathNameW(in.c_str(), shortName, MAX_PATH);
    if (n == 0 || n >= MAX_PATH || fs::path(shortName).filename() == in.filename()) std::cout << "skipped: short name (this disk has none)\n";
    else expect(!clash(shortName).empty(), "a short name");
#else
    std::cout << "skipped: short name (Windows only)\n";
#endif

    const std::string both = text(dir / "new.mid");
    {   // a project that exists leaves a .bak when it is replaced: that name counts as an output
        const std::string project = text(in), bak = project + ".bak";
        expect(mg::outputClash({{"--project", project, true}}, {{"the --base file", bak}}) ==
                   (std::filesystem::exists(mg::pathFromUtf8(project)) ? "the backup of --project is the --base file: " + bak + "; nothing was written" : std::string()),
               "a backup that is an input");
        expect(mg::outputClash({{"--project", project + ".new", true}}, {{"the --base file", project + ".new.bak"}}).empty(), "no backup of a new project");
    }
    expect(mg::outputClash({{"--out", both}, {"--project", both}}, {}) == "--out and --project are the same file: " + both + "; nothing was written",
           "two outputs that are one file");
    {   // MG-4870: the system cannot say whether two existing names are one file (this check answers in its place)
        const mg::FileIdentityQuestion noAnswer = [](const fs::path&, const fs::path&, std::error_code& failed) {
            failed = std::make_error_code(std::errc::permission_denied);
            return false;
        };
        const fs::path other = dir / "twin.mid", third = dir / "third.mid";
        put(other, "input");  // the same size, so only the system's answer could tell them apart
        put(third, "input");
        const auto ask = [&](const fs::path& out) { return mg::outputClash({{"--out", text(out)}}, {{"the input file", text(in)}}, noAnswer); };
        expect(ask(other) == "cannot tell whether --out and the input file are one file: " + text(other) + "; choose another name for --out; nothing was written", "not known, an input: " + ask(other));
        expect(ask(in) == "--out is the input file: " + text(in) + "; nothing was written", "the same name needs no answer: " + ask(in));
        expect(ask(dir / "new name.mid").empty(), "a file that does not exist is no other file");
        const auto two = mg::outputClash({{"--out", text(other)}, {"--project", text(third)}}, {}, noAnswer);
        expect(two == "cannot tell whether --project and --out are one file: " + text(third) + "; choose another name for --project; nothing was written", "not known, two outputs: " + two);
        expect(mg::compareFiles(other, in, noAnswer) == mg::SameFile::Unknown && mg::compareFiles(other, in) == mg::SameFile::No, "the three answers");
        expect(mg::compareFolders(dir / "x" / "y.mid", dir, noAnswer) == mg::SameFile::Unknown && mg::compareFolders(dir / "x" / "y.mid", dir) == mg::SameFile::Yes &&
                   mg::compareFolders(dir.parent_path() / "y.mid", dir) == mg::SameFile::No, "the three answers about a folder");
        const std::string cannot = mg::fileClash(text(other), {"", text(in)}, "the usual sentence", noAnswer);
        expect(cannot == "cannot tell whether " + text(other) + " and " + text(in) + " are one file; choose another name for " + text(other) + "; nothing was written",
               "not known is said, with a way out: " + cannot);
        expect(mg::fileClash(text(other), {text(third), text(in)}, "x").empty() && mg::fileClash(text(in), {text(other), text(in)}, "the usual sentence", noAnswer) == "the usual sentence" &&
                   mg::fileClash("", {text(in)}, "the usual sentence") == "the usual sentence", "one file and no name keep the usual sentence");
        expect(mg::placeText(mg::SameFile::Yes, in, "inside") == "inside" && mg::placeText(mg::SameFile::Unknown, in, "inside").rfind("cannot tell whether '", 0) == 0, "the sentence about a place");
        // two new names: the folders above decide, here by an answer that takes them for one (as a network path would be)
        const mg::FileIdentityQuestion oneFolder = [](const fs::path&, const fs::path&, std::error_code&) { return true; };
        fs::create_directories(dir / "left");
        fs::create_directories(dir / "right");
        expect(mg::compareFiles(dir / "left" / "new.mid", dir / "right" / "new.mid", oneFolder) == mg::SameFile::Yes &&
                   mg::compareFiles(dir / "left" / "sub" / "new.mid", dir / "right" / "sub" / "new.mid", oneFolder) == mg::SameFile::Yes, "two new names in one folder");
        expect(mg::compareFiles(dir / "left" / "new.mid", dir / "right" / "new.mid") == mg::SameFile::No && mg::compareFiles(dir / "left" / "a.mid", dir / "right" / "b.mid", oneFolder) == mg::SameFile::No,
               "two new names in two folders, and two names in one folder");
        expect(mg::compareFiles(dir / "left" / "new.mid", dir / "right" / "new.mid", noAnswer) == mg::SameFile::Unknown, "two new names, folders not known");
        expect(!mg::outputClash({{"--out", text(dir / "left" / "new.mid")}, {"--project", text(dir / "right" / "new.mid")}}, {}, oneFolder).empty(), "two new outputs that are one file");
        // a folder that is not there holds nothing: `import --into NEWDIR` is never refused for it
        expect(mg::compareInside(in, dir / "newdir", mg::CaseRule::Exact) == mg::SameFile::No && mg::compareInside(dir / "newdir" / "a.mid", dir / "newdir", mg::CaseRule::Exact) == mg::SameFile::Yes,
               "a folder that does not exist yet");
        const fs::path beside = dir / "beside";
        fs::create_directories(beside);
        expect(mg::isInsideDir(in, beside, mg::CaseRule::Exact, noAnswer) && !mg::isInsideDir(in, beside, mg::CaseRule::Exact), "not known counts as inside a project's folder");
        expect(mg::insideFolder(text(in), text(beside), noAnswer) && !mg::insideFolder(text(in), text(beside)), "not known counts as inside a folder that would be removed");
    }
    {   // MG-4755: the song inside the folder that an export would replace
        const fs::path folder = dir / "bundle";
        fs::create_directories(folder / "sub");
        put(folder / "sub" / "song.mid", "input");
        expect(mg::insideFolder(text(folder / "sub" / "song.mid"), text(folder)), "a file below the folder");
        expect(mg::insideFolder(text(fs::relative(folder / "sub" / "song.mid")), text(folder / "sub" / "..")), "a relative path and a .. in the folder's name");
        expect(!mg::insideFolder(text(in), text(folder)) && !mg::insideFolder(text(folder), text(folder)), "a file beside the folder");
        expect(!mg::insideFolder(text(dir / "bundle2" / "song.mid"), text(folder)), "a folder whose name begins the same");
        expect(!mg::insideFolder(text(dir / "none" / "song.mid"), text(dir / "none")), "no such folder");
        fs::create_symlink(folder / "sub" / "song.mid", dir / "into.mid", ec);
        if (ec) std::cout << "skipped: symbolic link into the folder (" << ec.message() << ")\n";
        else expect(mg::insideFolder(text(dir / "into.mid"), text(folder)), "a link into the folder");
    }
    {   // a list as long as `suggest --score-batch` allows
        std::vector<mg::NamedFile> made, read;
        for (int i = 0; i < 4096; ++i) {
            made.push_back({"made", text(dir / ("c" + std::to_string(i) + ".mid"))});
            read.push_back({"read", text(dir / ("s" + std::to_string(i) + ".mid"))});
        }
        expect(mg::outputClash(made, read).empty(), "4096 names without a clash");
        read.push_back({"the last", text(dir / "c4095.mid")});
        expect(mg::outputClash(made, read).rfind("made is the last: ", 0) == 0, "a clash at the end of a long list");
    }
    expect(mg::filesInPlace(mg::okStatus()) && mg::filesInPlace(mg::Status::fail("io.folder_flush", "x")) && !mg::filesInPlace(mg::Status::fail("io.write", "x")),
           "files are in place also when only the disk's confirmation is missing");
    expect(mg::existingFiles({both, text(in), text(dir / "older.mid")}) == std::vector<std::string>{text(in), text(dir / "older.mid")},
           "existingFiles keeps the order and leaves out what is not there");
}

// MG-5327: a name that is about to get MIDI. The ending counts in any case, a project also by its first bytes.
void midiCase(const fs::path& dir) {
    const auto why = [&](const fs::path& out, const std::string& way = {}) { return mg::midiOverSong({"--out", text(out)}, way); };
    const std::pair<std::string, std::string> endings[] = {{".mgproj", "project"}, {".mgl", "plan"}, {".mgchart", "chart"}};
    for (const auto& [ending, what] : endings) {
        const fs::path none = dir / ("none" + ending);
        expect(why(none) == "--out " + text(none) + " would be a MIDI file with the ending of a " + what + " (" + ending +
                                "); nothing was written. Choose a name that ends in .mid",
               "the ending " + ending + ": " + why(none));
        std::string capitals = ending;
        std::transform(capitals.begin(), capitals.end(), capitals.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        expect(!why(dir / ("none" + capitals)).empty(), "the ending " + capitals);
    }
    const std::string head = "{\"contentSha256\":\"" + std::string(64, 'a') + "\",\"format\":\"midigenesis.project\",\"formatVersion\":1";
    const fs::path kept = dir / "kept.mid";
    put(kept, head + "}\n{}\n");
    expect(why(kept, "; WAY") == "--out " + text(kept) + " is a MidiGenesis project, and a MIDI file would replace it; nothing was written. Choose another name that ends in .mid; WAY",
           "a project under another name: " + why(kept, "; WAY"));
    put(dir / "long", head + ",\"mglPlan\":\"" + std::string(100000, 'x') + "\"}\n{}\n");
    expect(!why(dir / "long").empty(), "a project with a long plan in its first line");
    put(dir / "cut", head);
    expect(!why(dir / "cut").empty(), "a project that is cut off after its mark");
    std::error_code ec;
    fs::create_hard_link(kept, dir / "hard.mid", ec);
    if (ec) std::cout << "skipped: hard link (" << ec.message() << ")\n";
    else expect(!why(dir / "hard.mid").empty(), "a hard link to a project");
    fs::create_symlink(kept, dir / "soft.mid", ec);
    if (ec) std::cout << "skipped: symbolic link (" << ec.message() << ")\n";
    else expect(!why(dir / "soft.mid").empty(), "a symbolic link to a project");

    // The other names of a plan and a chart, whose content has no mark.
    put(dir / "other.mgchart", "CHART 3\n");
    put(dir / "song.mgl", "MGL 1\n");
    fs::create_symlink(dir / "song.mgl", dir / "link.mid", ec);
    if (ec) std::cout << "skipped: symbolic link to a plan (" << ec.message() << ")\n";
    else expect(why(dir / "link.mid") == "--out " + text(dir / "link.mid") + " leads to the plan song.mgl, and a MIDI file would replace it; nothing was written. Choose another name that ends in .mid",
                "a link to a plan: " + why(dir / "link.mid"));
    const bool windows = fs::path("a\\b").filename() == "b";
    for (const char* tail : {".", " ", ". .", "::$DATA", ":notes", ".::$DATA"}) {
        for (const char* name : {"song.mgl", "none.MGCHART"}) {
            const std::string out = text(dir / name) + tail, said = mg::midiOverSong({"--out", out});
            expect(windows ? said.find(out + " would be a MIDI file with the ending of a ") != std::string::npos : said.empty(), "the name " + out + ": " + said);
        }
        const std::string out = text(kept) + tail;
        expect(windows != mg::midiOverSong({"--out", out}).empty(), "a project under the name " + out);
        expect(mg::midiOverSong({"--out", text(dir / "new.mid") + tail}).empty(), std::string("allowed: new.mid") + tail);
    }
    const fs::path shortName = dir / "OTHER~1.MGC";
    if (!fs::exists(shortName, ec)) std::cout << "skipped: short name (this disk makes none)\n";
    else expect(why(shortName).find(" leads to the chart other.mgchart, and a MIDI file would replace it") != std::string::npos, "a short name: " + why(shortName));

    put(dir / "older.mid", "MThd and so on");
    put(dir / "notes.txt", "my notes about the \"midigenesis.project\" format");
    put(dir / "other.json", "{\"a\": 1}\n{\"format\": \"midigenesis.project\"}\n");
    put(dir / "empty.mid", "");
    fs::create_directories(dir / "folder");
    for (const char* name : {"older.mid", "notes.txt", "other.json", "empty.mid", "folder", "none.mid", "none", "mgl", "song.mgl.mid"})
        expect(why(dir / name).empty(), std::string("allowed: ") + name + ": " + why(dir / name));
    expect(mg::midiOverSong({"--out", ""}).empty(), "a name that was not given");
}

// Three targets: an old one, a new one and an old one with a backup.
struct Set {
    fs::path a, b, c;
    std::vector<mg::FileToWrite> files;
};
Set makeSet(const fs::path& dir) {
    Set s{dir / "a.mid", dir / "b.mid", dir / "c.mgproj", {}};
    put(s.a, "old a");
    put(s.c, "old c");
    put(dir / "c.mgproj.bak", "older c");
    s.files = {{text(s.a), "new a"}, {text(s.b), "new b"}, {text(s.c), "new c", true}};
    return s;
}

void setCase(const fs::path& work) {
    {
        const fs::path dir = fresh(work, "whole");
        const Set s = makeSet(dir);
        // MG-4846: the names go to the message only when that message does not name the state of each file itself.
        const std::string mixed = "cannot write 'b': x; new: a; as before: b";
        expect(mg::withFileNames({"io.open", "cannot write 'b': x; no file was changed"}, {{"a", ""}, {"b", ""}}) == "cannot write 'b': x; no file was changed (a, b)" &&
                   mg::withFileNames({"io.rename", mixed}, {{"a", ""}, {"b", ""}}) == mixed &&
                   mg::withFileNames({"io.folder_flush", "'b' was replaced"}, {{"a", ""}, {"b", ""}}) == "'b' was replaced; all files are new (a, b)", "the names of all files in the message");
        const auto st = mg::writeFilesTogether(s.files);
        expect(st.ok() && get(s.a) == "new a" && get(s.b) == "new b" && get(s.c) == "new c" && get(dir / "c.mgproj.bak") == "old c", "a whole set");
        expect(names(dir) == std::set<std::string>{"a.mid", "b.mid", "c.mgproj", "c.mgproj.bak"}, "a whole set leaves no working file");
    }
    const auto asBefore = [](const fs::path& dir, const Set& s) {
        return get(s.a) == "old a" && !fs::exists(s.b) && get(s.c) == "old c" && get(dir / "c.mgproj.bak") == "older c" &&
               names(dir) == std::set<std::string>{"a.mid", "c.mgproj", "c.mgproj.bak"};
    };
    for (const std::string failing : {"a.mid", "b.mid", "c.mgproj.bak", "c.mgproj"})
        for (const SaveStep step : {SaveStep::Flush, SaveStep::Replace}) {
            const fs::path dir = fresh(work, "fault");
            const Set s = makeSet(dir);
            const auto st = mg::writeFilesTogether(s.files, [&](const std::string& path, bool puttingBack) {
                return !puttingBack && path == text(dir / failing) ? step : SaveStep::None;
            });
            expect(!st.ok() && st.error().code == (step == SaveStep::Flush ? "io.flush" : "io.rename"), "fault code at " + failing);
            expect(!st.ok() && st.error().message.rfind("cannot write '" + text(dir / failing) + "': ", 0) == 0 &&
                       st.error().message.ends_with("; no file was changed"), "fault message at " + failing + (st ? "" : ": " + st.error().message));
            expect(asBefore(dir, s), "everything is as before after a fault at " + failing);
        }
    {
        // A target that is a folder is found while preparing.
        const fs::path dir = fresh(work, "folder");
        Set s = makeSet(dir);
        fs::create_directory(s.b);
        const auto st = mg::writeFilesTogether(s.files);
        expect(!st.ok() && st.error().message.ends_with("a folder has that name; no file was changed"), "a folder in the way");
        expect(get(s.a) == "old a" && get(s.c) == "old c" && names(dir).size() == 4, "a folder in the way changes nothing");
    }
    {
        // The third file fails and the first cannot be put back: the message is the whole truth.
        const fs::path dir = fresh(work, "stuck");
        const Set s = makeSet(dir);
        const auto st = mg::writeFilesTogether(s.files, [&](const std::string& path, bool puttingBack) {
            return path == text(puttingBack ? s.a : s.c) ? SaveStep::Replace : SaveStep::None;
        });
        const std::string m = st.ok() ? "" : st.error().message;
        expect(m.find("; new: " + text(s.a) + "; as before: " + text(s.b) + ", " + text(s.c) + ".bak, " + text(s.c) + ";") != std::string::npos, "states: " + m);
        const std::string lead = "; the earlier content of " + text(s.a) + " is kept in ";
        const auto at = m.find(lead);
        expect(at != std::string::npos && get(mg::pathFromUtf8(m.substr(at + lead.size()))) == "old a", "the kept copy holds the earlier content: " + m);
        expect(get(s.a) == "new a" && !fs::exists(s.b) && get(s.c) == "old c", "the files are as the message says");
    }
    {
        // Not confirmed by the disk: everything is in place and it is still reported.
        const fs::path dir = fresh(work, "unconfirmed");
        const Set s = makeSet(dir);
        const auto st = mg::writeFilesTogether(s.files, [&](const std::string& path, bool) { return path == text(s.a) ? SaveStep::FolderFlush : SaveStep::None; });
        expect(!st.ok() && st.error().code == "io.folder_flush" && get(s.a) == "new a" && get(s.b) == "new b" && get(s.c) == "new c" &&
                   st.error().message.find("' was written, but the disk didn't confirm that it is stored") != std::string::npos,
               "a set the disk did not confirm");
    }
    {
        const fs::path dir = fresh(work, "same");
        put(dir / "p.mgproj", "old");
        for (const std::string other : {"p.mgproj", "p.mgproj.bak"}) {
            const auto st = mg::writeFilesTogether({{text(dir / other), "x"}, {text(dir / "p.mgproj"), "y", true}});
            expect(!st.ok() && st.error().code == "io.same_file" && get(dir / "p.mgproj") == "old" && names(dir).size() == 1, "one file twice: " + other);
        }
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(output_files_check, int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: output_files_check <work>\n";
        return 2;
    }
    const fs::path work = fs::absolute(argv[1]);
    namesCase(fresh(work, "names"));
    midiCase(fresh(work, "midi"));
    setCase(work);
    if (g_failures) return 1;
    std::cout << "output_files_check: OK\n";
    return 0;
}
