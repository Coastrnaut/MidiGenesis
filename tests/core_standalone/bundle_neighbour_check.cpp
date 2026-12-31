// MG-3924 (part e of MG-2119, CAP-0502 AC-6): a bundle replace that fails part-way, or succeeds, leaves the folders
// beside it that have similar names unchanged; section clips whose names give the same folder get two folders, and an
// explicit clip list with both names is refused as duplicate name. A file that another program has open while the folders are
// moved is waited for; one that stays open leaves the old bundle, and no unfinished folder. Offline; writes only under its scratch folder.
// Usage: mg_core_tests bundle_neighbour_check <scratch dir>
#include "mg_test_main.h"
#include <algorithm>
#include <cstdlib>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "../support/held_file.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/generators/song.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;

using Snapshot = std::map<std::string, std::string>;  // relative file name -> bytes

int failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream o;
    o << in.rdbuf();
    return o.str();
}

void writeAll(const fs::path& p, const std::string& bytes) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << bytes;
}

// Every regular file under dir with its bytes; links are listed by name and not followed.
Snapshot snapshot(const fs::path& dir) {
    Snapshot s;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, fs::directory_options::none, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        const auto rel = pathToUtf8(fs::relative(it->path(), dir));
        if (it->is_symlink()) s[rel] = "<link>";
        else if (it->is_regular_file()) s[rel] = readAll(it->path());
        else s[rel + "/"] = "";
    }
    return s;
}

std::string firstDifference(const Snapshot& a, const Snapshot& b) {
    for (const auto& [k, v] : a) {
        const auto f = b.find(k);
        if (f == b.end()) return k + " is gone";
        if (f->second != v) return k + " changed";
    }
    for (const auto& [k, v] : b)
        if (!a.count(k)) return k + " is new";
    return "";
}

Composition song(int seed) {
    gen::ComposeRequest r;
    r.title = "song";
    r.preset = "synthwave";
    r.seed = seed;
    r.form = "intro:2,verse:4";
    auto c = gen::composeSong(r);
    if (!c) throw std::runtime_error("composeSong: " + c.error().message);
    return c.value();
}

exporter::BundleOptions quick() {
    exporter::BundleOptions bo;
    bo.renderAudio = false;
    bo.includeVariations = false;
    return bo;
}

// The neighbours and their snapshots.
struct Neighbours {
    std::map<std::string, Snapshot> before;
    std::string changed(const fs::path& parent) const {
        for (const auto& [name, snap] : before) {
            const auto d = firstDifference(snap, snapshot(parent / pathFromUtf8(name)));
            if (!d.empty()) return name + ": " + d;
        }
        return "";
    }
};

Neighbours makeNeighbours(const fs::path& parent) {
    Neighbours n;
    std::vector<std::string> names = {"song 2", "song.previous-x", "song.partial-x"};
    // "Song" only where the volume tells it apart from "song".
    std::error_code ec;
    const fs::path upper = parent / "Song";
    if (fs::exists(upper, ec) && fs::equivalent(upper, parent / "song", ec)) {
        std::cout << "Song: not told apart on this volume\n";
    } else {
        fs::create_directory(upper, ec);
        if (!ec && !fs::equivalent(upper, parent / "song", ec)) names.push_back("Song");
        else std::cout << "Song: not told apart on this volume\n";
    }
    for (const auto& name : names) {
        const fs::path d = parent / pathFromUtf8(name);
        writeAll(d / "note.txt", "neighbour " + name + "\n");
        writeAll(d / "inner" / "song.mid", std::string("MThd neighbour bytes of ") + name);
        n.before[name] = snapshot(d);
    }
    std::cout << "neighbours: " << n.before.size() << "\n";
    return n;
}

// A link to a folder: symbolic, or a junction where Windows doesn't allow that.
bool linkFolder(const fs::path& link, const fs::path& to) {
    std::error_code ec;
    fs::create_directory_symlink(to, link, ec);
#ifdef _WIN32
    if (ec) (void)std::system(("mklink /J \"" + pathToUtf8(fs::path(link).make_preferred()) + "\" \"" + pathToUtf8(fs::path(to).make_preferred()) + "\" >nul").c_str());
#endif
    return fs::equivalent(link, to, ec) && !ec;
}

void checkNeighbours(const fs::path& scratch) {
    const fs::path parent = scratch / "parent";
    std::error_code ec;
    // Neighbours that are links to a folder elsewhere: not followed, not changed. They are taken away before the folder is emptied.
    const fs::path elsewhere = scratch / "elsewhere";
    const std::vector<fs::path> links = {parent / "song 3", parent / "song.partial-y", parent / "song.previous-y"};
    for (const auto& link : links) fs::remove(link, ec);
    fs::remove_all(parent, ec);
    fs::create_directories(parent);
    const Composition a = song(3924), b = song(3925);

    auto first = exporter::exportBundle(a, nullptr, pathToUtf8(parent), "song", quick());
    expect(first.ok(), "first export of song: " + (first.ok() ? std::string() : first.error().message));
    if (!first.ok()) return;
    const Snapshot songBefore = snapshot(parent / "song");
    const std::vector<std::string> files = first.value().files;
    expect(!files.empty(), "the bundle lists its files");

    const Neighbours n = makeNeighbours(parent);
    writeAll(elsewhere / "note.txt", "elsewhere\n");
    writeAll(elsewhere / "inner" / "song.mid", "MThd elsewhere");
    const Snapshot behind = snapshot(elsewhere);
    for (const auto& link : links) expect(linkFolder(link, elsewhere), "a link to a folder can be made: " + pathToUtf8(link));
    const auto linksKept = [&](const std::string& when) {
        for (const auto& link : links) expect(fs::equivalent(link, elsewhere, ec) && !ec, "the link " + pathToUtf8(link.filename()) + " is still there " + when);
        const auto d = firstDifference(behind, snapshot(elsewhere));
        expect(d.empty(), "the folder behind the links is unchanged " + when + ": " + d);
    };

    int points = 0;
    // MG-3924 (FR-001): every written file is a fault point, manifest.json (written last, before the swap) included.
    expect(std::find(files.begin(), files.end(), "manifest.json") != files.end(), "the bundle lists manifest.json");
    for (const auto& file : files) {
        auto opt = quick();
        opt.replace = true;
        opt.failAfterFile = file;
        auto r = exporter::exportBundle(b, nullptr, pathToUtf8(parent), "song", opt);
        ++points;
        expect(!r.ok(), "a replace failing after " + file + " fails");
        expect(fs::is_directory(parent / "song"), "song still exists after a failure after " + file);
        const auto d = n.changed(parent);
        expect(d.empty(), "neighbours unchanged after a failure after " + file + ": " + d);
        linksKept("after a failure after " + file);
    }
    {
        auto opt = quick();
        opt.replace = true;
        opt.failAfterSwap = true;
        auto r = exporter::exportBundle(b, nullptr, pathToUtf8(parent), "song", opt);
        ++points;
        expect(!r.ok(), "a replace failing at the swap fails");
        expect(fs::is_directory(parent / "song"), "song still exists after a failure at the swap");
        const auto d = n.changed(parent);
        expect(d.empty(), "neighbours unchanged after a failure at the swap: " + d);
        linksKept("after a failure at the swap");
    }
    expect(firstDifference(songBefore, snapshot(parent / "song")).empty(), "song keeps its old bytes after the failed replaces");
    std::cout << "fault points: " << points << "\n";

    {
        auto opt = quick();
        opt.replace = true;
        auto r = exporter::exportBundle(b, nullptr, pathToUtf8(parent), "song", opt);
        expect(r.ok(), "a successful replace: " + (r.ok() ? std::string() : r.error().message));
        const auto d = n.changed(parent);
        expect(d.empty(), "neighbours unchanged after a successful replace: " + d);
        linksKept("after a successful replace");
    }
    for (const auto& link : links) fs::remove(link, ec);  // the links only
    expect(firstDifference(behind, snapshot(elsewhere)).empty(), "taking the links away leaves the folder behind them");

    // Planted fault touch-neighbour: the comparison must see a changed byte.
    {
        const fs::path victim = parent / "song 2" / "note.txt";
        const std::string old = readAll(victim);
        writeAll(victim, old + "x");
        expect(!n.changed(parent).empty(), "planted touch-neighbour is reported");
        writeAll(victim, old);
        expect(n.changed(parent).empty(), "restored neighbour compares equal again");
        std::cout << "planted touch-neighbour: reported\n";
    }
}

void checkClips() {
    Composition c = song(3926);
    Section v1;
    v1.label = "Verse/1";
    v1.type = "verse";
    v1.startBar = 0;
    v1.bars = 2;
    Section v2 = v1;
    v2.label = "Verse:1";
    v2.startBar = 2;
    c.sections = {v1, v2};

    exporter::ProductionOptions opt;
    opt.clips = exporter::sectionClips(c);
    auto preview = exporter::clipPreview(c, opt);
    expect(preview.ok(), "section clips preview: " + (preview.ok() ? std::string() : preview.error().message));
    if (preview.ok()) {
        std::set<std::string> folders;
        std::istringstream lines(preview.value());
        std::string line;
        int count = 0;
        while (std::getline(lines, line)) {
            const auto at = line.find(" folder=");
            if (at == std::string::npos) continue;
            ++count;
            folders.insert(line.substr(at + 8));
        }
        std::cout << preview.value();
        expect(count == 2 && folders.size() == 2, "two section clips in two different folders");
    }

    exporter::ProductionOptions explicitList;
    explicitList.clips = {{"Verse/1", 1, 2, ""}, {"Verse:1", 3, 2, ""}};
    auto refused = exporter::clipPreview(c, explicitList);
    expect(!refused.ok(), "an explicit list with both names is refused");
    if (!refused.ok()) {
        expect(refused.error().message.find("duplicate name") != std::string::npos, "the refusal names duplicate name: " + refused.error().message);
        std::cout << "explicit list: " << refused.error().code << " " << refused.error().message << "\n";
    }
}

// Another program has a file of a bundle open while its folder is moved. Windows refuses the move for that time; elsewhere nothing is held.
// Red on the code before 2026-12-31, which tried each move once.
void checkHeldFolders(const fs::path& scratch) {
    using namespace std::chrono_literals;
    const Composition a = song(3924), b = song(3925);
    // step: when the file is taken; old: whether a bundle is replaced; held: the folder it is in (a name that ends in "-": what it begins with).
    struct Case { const char* name; const char* step; bool old; const char* held; const char* refusal; };
    for (const Case& c : {Case{"new bundle", "between_moves", false, "song.partial-", "cannot move new bundle into place"},
                          Case{"new bundle in place of the old one", "between_moves", true, "song.partial-", "cannot move new bundle into place; previous bundle restored"},
                          Case{"old bundle", "before_moves", true, "song", "cannot move existing bundle aside; it was not changed"}})
        for (const auto hold : {700ms, 6000ms}) {
            const std::string name = std::string("a file of the ") + c.name + " is open for " + std::to_string(hold.count()) + " ms";
            const fs::path parent = scratch / "held";
            fs::remove_all(parent);
            fs::create_directories(parent);
            if (c.old) expect(exporter::exportBundle(a, nullptr, pathToUtf8(parent), "song", quick()).ok(), name + ": the first export");
            const Snapshot before = snapshot(parent / "song");
            std::unique_ptr<test::HeldFile> other;
            auto opt = quick();
            opt.replace = true;
            opt.onSwapStep = [&](const char* step) {
                if (std::string(step) != c.step) return;
                for (const auto& e : fs::directory_iterator(parent))
                    if (const std::string n = pathToUtf8(e.path().filename()), h = c.held; h.back() == '-' ? n.rfind(h, 0) == 0 : n == h) other = std::make_unique<test::HeldFile>(e.path() / "manifest.json", test::Shares::Everything, hold);
            };
            const auto r = exporter::exportBundle(b, nullptr, pathToUtf8(parent), "song", opt);
            expect(other && other->held(), name + ": the test could not hold it");
            const std::string said = r.ok() ? "exported" : r.error().code + " " + r.error().message;
            if (hold == 700ms || !test::kHoldsBlock) {
                expect(r.ok() && firstDifference(before, snapshot(parent / "song")) != "", name + ": the new bundle is there: " + said);
                if constexpr (test::kHoldsBlock) expect(std::chrono::steady_clock::now() >= other->until(), name + ": the hold really was in the way");
            } else {
                expect(!r.ok() && said == std::string("bundle.swap ") + c.refusal, name + ": refused as before: " + said);
                expect(firstDifference(before, snapshot(parent / "song")).empty(), name + ": the old bundle is as it was");
            }
            std::string left;
            for (const auto& e : fs::directory_iterator(parent))
                if (e.path().filename() != "song") left += " " + pathToUtf8(e.path().filename());
            expect(left.empty(), name + ": nothing else is left:" + left);
            if (other) other->wait();
        }
    for (const auto hold : {700ms, 6000ms}) {  // the copy that an interrupted export left is put back first
        const std::string name = "a file of the copy that is put back is open for " + std::to_string(hold.count()) + " ms";
        const fs::path parent = scratch / "held", kept = parent / "song.previous-1a2-3b4c5d6e7f-1";
        fs::remove_all(parent);
        fs::create_directories(parent);
        expect(exporter::exportBundle(a, nullptr, pathToUtf8(parent), "song", quick()).ok(), name + ": the first export");
        fs::rename(parent / "song", kept);
        const Snapshot before = snapshot(kept);
        test::HeldFile other(kept / "manifest.json", test::Shares::Everything, hold);
        const auto r = exporter::exportBundle(b, nullptr, pathToUtf8(parent), "song", quick());  // without replace: only the copy comes back
        const std::string said = r.ok() ? "exported" : r.error().code + " " + r.error().message;
        const bool back = hold == 700ms || !test::kHoldsBlock;
        expect(!r.ok() && r.error().code == (back ? "bundle.exists" : "bundle.swap"), name + ": " + said);
        expect(firstDifference(before, snapshot(back ? parent / "song" : kept)).empty() && fs::exists(back ? kept : parent / "song") == false, name + ": one whole copy: " + said);
        other.wait();
    }
    std::cout << "held folders: checked\n";
}

}  // namespace

MG_TEST_MAIN_ARGS(bundle_neighbour_check, int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: bundle_neighbour_check <scratch dir>\n";
        return 2;
    }
    const fs::path scratch = pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::create_directories(scratch, ec);
    try {
        checkNeighbours(scratch);
        checkClips();
        checkHeldFolders(scratch);
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
    if (failures) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "bundle_neighbour_check: OK\n";
    return 0;
}
