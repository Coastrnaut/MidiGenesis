// MG-4859 (Qt-free): what a file held by another program is called, and the writers that MG-5245 left out. An export and the .bak copy of
// a save wait for the hold (3 s here; the export waits 5 s, on the window's thread 1 s); after that the text says who is in the way.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>

#include "held_file.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/export/visual.h"
#include "midigenesis/midi/smf.h"

namespace {

namespace fs = std::filesystem;
namespace platform = mg::platform;
using namespace std::chrono_literals;
using mg::test::HeldFile;
using mg::test::kHoldsBlock;
using mg::test::Shares;
using Clock = std::chrono::steady_clock;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
void put(const fs::path& p, const std::string& s) { std::ofstream(p, std::ios::binary) << s; }
std::string get(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}
bool has(const std::string& text, std::string_view what) { return text.find(what) != std::string::npos; }

mg::Composition song() {
    mg::Composition c;
    c.title = "Held song";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 480, 64, 90});
    c.tracks.push_back(t);
    return c;
}

// Opens the first .mid file of the first unfinished folder in `root` as soon as it is there, as a scanner does.
class Scanner {
public:
    Scanner(fs::path root, std::chrono::milliseconds howLong) : thread_([this, root = std::move(root), howLong] {
        while (!over_) {
            std::error_code ec;
            for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
                if (it->path().extension() != ".mid" || !has(mg::pathToUtf8(it->path()), ".partial")) continue;
                held_ = std::make_unique<HeldFile>(it->path(), Shares::Everything, howLong);
                return;
            }
            std::this_thread::yield();  // no sleep: a timer tick (about 15 ms) can be longer than the whole export on a fast disk
        }
    }) {}
    ~Scanner() { end(); }
    bool caught() { return end(), held_ && held_->held(); }

private:
    void end() {
        over_ = true;
        if (thread_.joinable()) thread_.join();
        if (held_) held_->release();
    }
    std::atomic<bool> over_{false};
    std::unique_ptr<HeldFile> held_;
    std::thread thread_;
};

// The export runs until the scanner has caught it once (at most 30 times); every one must succeed, or, with `refused`, be refused by name.
template <class Export>
void whileScanned(const fs::path& root, std::chrono::milliseconds hold, bool refused, const std::string& name, const Export& run) {
    bool caught = false;
    for (int attempt = 0; attempt < 30 && !caught; ++attempt) {
        const fs::path parent = root / (name + std::to_string(attempt));
        fs::create_directories(parent);
        Scanner scanner(parent, hold);
        const auto start = Clock::now();
        const std::string error = run(mg::pathToUtf8(parent));
        const auto took = Clock::now() - start;
        caught = scanner.caught();
        if (!caught || !refused || !kHoldsBlock) {
            check(error.empty(), name + ": the export goes through after the hold: " + error);
            continue;
        }
        check(has(error, "another program has ") && has(error, ".mid open"), name + ": the text names the held file: " + error);
        check(took < 4s, name + ": the window's thread waits about a second");
        for (const auto& e : fs::directory_iterator(parent)) check(has(mg::pathToUtf8(e.path()), ".partial"), name + ": no finished folder");
    }
    check(caught, name + ": the scanner never caught the export in 30 tries");
}

}  // namespace

MG_TEST_MAIN(mg4859_held_exports_check) {
    const fs::path root = fs::temp_directory_path() / ("mg4859_held_" + std::to_string(platform::currentProcessId()));
    fs::remove_all(root);
    fs::create_directories(root);

    // How the file can be read now.
    const fs::path file = root / "one.txt";
    check(platform::fileStateNow(file) == platform::FileState::Unknown, "a missing file is not held");
    put(file, "text");
    check(platform::fileStateNow(file, true) == platform::FileState::Unknown, "a free file is not held");
    {
        HeldFile held(file, Shares::Nothing, 60s);
        check(held.held() && (platform::fileStateNow(file) == platform::FileState::Held) == kHoldsBlock, "a file that nobody else may read is held");
    }
    {
        HeldFile held(file, Shares::Read, 60s);
        check(held.held() && platform::fileStateNow(file) == platform::FileState::Unknown, "others may read it");
        check((platform::fileStateNow(file, true) == platform::FileState::Held) == kHoldsBlock, "but not write it");
    }
    platform::setOnlineOnlyForTest(file);
    check(platform::fileStateNow(file) == platform::FileState::OnlineOnly, "the planted file is only online");
    platform::setOnlineOnlyForTest({});

    // The .bak copy of a save: a file that can't even be read for a while.
    const std::string project = mg::pathToUtf8(root / "song.mgproj");
    check(mg::saveProject(project, song()).ok(), "the first save");
    const std::string first = get(mg::pathFromUtf8(project));
    {
        HeldFile held(mg::pathFromUtf8(project), Shares::Nothing, 1500ms);
        const auto saved = mg::saveProject(project, song());
        check(saved.ok(), "a save with a .bak copy waits: " + (saved.ok() ? std::string() : saved.error().message));
    }
    if constexpr (kHoldsBlock) {
        const platform::HeldFileWait brief(100ms);
        {
            HeldFile held(mg::pathFromUtf8(project), Shares::Nothing, 60s);
            const auto saved = mg::saveProject(project, song());
            check(!saved.ok() && has(saved.error().message, platform::kHeldText), "a refused project save says why: " + (saved.ok() ? std::string("saved") : saved.error().message));
        }
        check(get(mg::pathFromUtf8(project)) == first, "the old project is unchanged");
        const fs::path midi = root / "song.mid";
        put(midi, "old");
        {
            HeldFile held(midi, Shares::Everything, 60s);
            const auto saved = mg::midi::writeFileAtomic(mg::pathToUtf8(midi), {1, 2, 3});
            check(!saved.ok() && has(saved.error().message, platform::kHeldText), "a refused MIDI save says why: " + (saved.ok() ? std::string("saved") : saved.error().message));
        }
        check(get(midi) == "old", "the old MIDI file is unchanged");
    }

    const auto production = [](const std::string& parent) {
        const auto r = mg::exporter::exportProductionMidi(song(), parent, {});
        return r.ok() ? std::string() : r.error().message;
    };
    const auto audiovisual = [](const std::string& parent) {
        const auto r = mg::exporter::exportAudiovisual(song(), parent, "show", {});
        return r.ok() ? std::string() : r.error().message;
    };
    whileScanned(root, 3s, false, "production", production);
    whileScanned(root, 3s, false, "audiovisual", audiovisual);
    {
        const platform::HeldFileWait window(250ms);  // as on the window's thread
        whileScanned(root, 60s, true, "production, window", production);
    }

    fs::remove_all(root);
    if (failures == 0) std::printf("mg4859_held_exports_check: OK\n");
    return failures == 0 ? 0 : 1;
}
