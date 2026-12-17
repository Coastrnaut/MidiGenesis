// MG-1092 US2 (R8F40-AC01): a writer of song revisions killed at a random moment and while held before the replace.
// Process kill only (TerminateProcess / SIGKILL of the test's own child); no power cut is simulated or claimed.
#include <chrono>
#include <cstdio>
#include <map>
#include <optional>
#include <sstream>
#include <thread>

#include "midigenesis/core/hash.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "rel_support.h"
#include "subprocess.h"

namespace mgrel {
namespace {

constexpr std::uint64_t kSeed = 1092;
constexpr int kRounds = 20;

std::string revHash(int k) { return mg::sha256Hex(mg::projectText(revisionSong(k))); }

// "ACK <k> <sha>" lines of `text` into k -> sha.
void parseAcks(const std::string& text, std::map<int, std::string>& acks) {
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream l(line);
        std::string tag, sha;
        int k = 0;
        if (l >> tag >> k >> sha && tag == "ACK") acks[k] = sha;
    }
}

}  // namespace

int crashChild(int argc, char** argv) {
    if (argc < 4) return 2;
    const fs::path dir = mg::pathFromUtf8(argv[2]);
    const std::string how = argv[3];
    const fs::path target = dir / "song.mgproj";
    if (how == "loop") {
        for (int k = 1;; ++k) {
            const auto saved = mg::saveProject(mg::pathToUtf8(target), revisionSong(k));
            if (!saved.ok()) {
                std::fprintf(stderr, "save %d: %s %s\n", k, saved.error().code.c_str(), saved.error().message.c_str());
                return 4;
            }
            std::printf("ACK %d %s\n", k, revHash(k).c_str());
            std::fflush(stdout);
        }
    }
    if (how == "paused") {
        writeFile(dir / "marker", "started");
        mg::platform::SaveOptions o;
        o.pauseBeforeReplace = true;
        (void)mg::platform::saveAtomic(target, mg::projectText(revisionSong(2)), o);  // blocks until killed
        return 3;
    }
    return 2;
}

void crashLoop(const std::string& launcher) {
    const fs::path work = workRoot("crash_loop");
    mg::RandomStream rng(kSeed);
    note("seed", std::to_string(kSeed));
    int files = 0, newer = 0, atAck = 0, leftoverCount = 0;
    for (int round = 0; round < kRounds; ++round) {
        const fs::path dir = work / ("round" + std::to_string(round));
        std::error_code ec;
        fs::create_directories(dir, ec);
        const fs::path target = dir / "song.mgproj";
        const int delayMs = 20 + static_cast<int>(rng.below(381));
        std::map<int, std::string> acks;
        {
            mgh::RunSpec spec;
            spec.program = launcher;
            spec.args = {"reliability_check", "crash_child", mg::pathToUtf8(dir), "loop"};
            spec.timeoutSeconds = 120.0;
            mgh::Session child(spec);
            expect(child.started(), "round " + std::to_string(round) + ": child started");
            if (!child.started()) continue;
            auto first = child.readLine(60.0);
            expect(first.has_value(), "round " + std::to_string(round) + ": first save reported within 60 s");
            if (first) parseAcks(*first, acks);
            std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
            const int status = child.wait(0.01);  // times out and kills the child tree
            if (!child.timedOut())
                std::cerr << "writer exited " << status << " before interruption: " << child.stderrText() << '\n';
            expect(child.timedOut(), "round " + std::to_string(round) + ": child killed while writing");
            parseAcks(child.stdoutRest(), acks);
        }
        if (!fs::exists(target)) {
            std::cout << "round " << round << ": no_file\n";
            continue;
        }
        ++files;
        const int lastAck = acks.empty() ? 0 : acks.rbegin()->first;
        for (const auto& [k, sha] : acks) expect(sha == revHash(k), "round " + std::to_string(round) + ": ACK hash of rev " + std::to_string(k));
        const std::string fileSha = mg::sha256Hex(readFile(target));
        std::optional<int> which;
        if (lastAck > 0 && fileSha == revHash(lastAck)) which = lastAck;
        else if (fileSha == revHash(lastAck + 1)) which = lastAck + 1;
        std::cout << "round " << round << ": delay_ms=" << delayMs << " last_ack=" << lastAck
                  << " last_ack_sha=" << (lastAck ? revHash(lastAck) : std::string("-")) << " file_sha=" << fileSha
                  << " file_rev=" << (which ? std::to_string(*which) : std::string("none")) << "\n";
        expect(which.has_value(), "round " + std::to_string(round) + ": file is the last accepted revision or the next complete one");
        if (which && *which > lastAck) ++newer;
        if (which && *which == lastAck) ++atAck;
        auto loaded = mg::loadProject(mg::pathToUtf8(target));
        expect(loaded.ok(), "round " + std::to_string(round) + ": the file loads");
        if (loaded.ok() && which) expect(mg::projectText(loaded.value()) == mg::projectText(revisionSong(*which)), "round " + std::to_string(round) + ": loaded content equals the revision");
        leftoverCount += static_cast<int>(leftovers(target).size());
        for (const auto& p : leftovers(target)) fs::remove(p, ec);
    }
    count("rounds", kRounds);
    count("files", files);
    count("at_last_ack", atAck);
    count("newer_than_reported", newer);
    count("leftover_temp_files", leftoverCount);
    expect(files >= 15, "at least 15 of 20 rounds reached a file");
    // The folder stays usable: one more save and load.
    const fs::path last = work / "after" / "song.mgproj";
    std::error_code ec;
    fs::create_directories(last.parent_path(), ec);
    expect(mg::saveProject(mg::pathToUtf8(last), revisionSong(99)).ok() && mg::loadProject(mg::pathToUtf8(last)).ok(), "save after the kills");
    cleanupOnSuccess(work);
}

void crashPaused(const std::string& launcher) {
    const fs::path dir = workRoot("crash_paused");
    const fs::path target = dir / "song.mgproj";
    expect(mg::saveProject(mg::pathToUtf8(target), revisionSong(1)).ok(), "revision 1 saved");
    {
        mgh::RunSpec spec;
        spec.program = launcher;
        spec.args = {"reliability_check", "crash_child", mg::pathToUtf8(dir), "paused"};
        spec.timeoutSeconds = 120.0;
        mgh::Session child(spec);
        expect(child.started(), "child started");
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        while ((!fs::exists(dir / "marker") || leftovers(target).empty()) && std::chrono::steady_clock::now() < until)
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        expect(!leftovers(target).empty(), "child wrote its temporary file within 60 s");
        std::this_thread::sleep_for(std::chrono::milliseconds(300));  // let the child flush before the kill
        (void)child.wait(0.1);
        expect(child.timedOut(), "child killed while held before the replace");
    }
    const std::string fileSha = mg::sha256Hex(readFile(target));
    note("rev1_sha", revHash(1));
    note("file_sha", fileSha);
    expect(fileSha == revHash(1), "the file is revision 1 byte for byte");
    const auto left = leftovers(target);
    count("leftover_temp_files", static_cast<long long>(left.size()));
    expect(left.size() == 1, "the killed writer's temporary file is left beside the song");
    auto loaded = mg::loadProject(mg::pathToUtf8(target));
    expect(loaded.ok() && mg::projectText(loaded.value()) == mg::projectText(revisionSong(1)), "the song loads as revision 1, not the temporary file");
    expect(mg::saveProject(mg::pathToUtf8(target), revisionSong(2)).ok(), "next save succeeds");
    auto again = mg::loadProject(mg::pathToUtf8(target));
    expect(again.ok() && mg::projectText(again.value()) == mg::projectText(revisionSong(2)), "the next save replaces the song with revision 2");
    std::error_code ec;
    for (const auto& p : left) fs::remove(p, ec);
    cleanupOnSuccess(dir);
}

}  // namespace mgrel
