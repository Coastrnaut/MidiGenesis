// MG-5245 (Qt-free): saving, checking and reading a file that another program has open for a moment. Holds of 0.5 s and 2 s change
// nothing; a longer one is refused with the file's name; what isn't a hold is answered at once; the window's thread waits briefly.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>

#include "held_file.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/jobs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace {

namespace fs = std::filesystem;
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
bool has(const std::string& text, const std::string& what) { return text.find(what) != std::string::npos; }
long long msSince(Clock::time_point t) { return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t).count(); }
int filesIn(const fs::path& dir) {
    int n = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
        (void)e;
        ++n;
    }
    return n;
}

}  // namespace

MG_TEST_MAIN(held_file_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_held_file_" + std::to_string(mg::platform::currentProcessId()));
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path file = root / "record.json";

    for (const auto hold : {500ms, 2000ms})
        for (const Shares shares : {Shares::Everything, Shares::ReadWrite, Shares::Nothing}) {
            const std::string name = std::to_string(hold.count()) + " ms, sharing " + std::to_string(static_cast<int>(shares));
            put(file, "old");
            HeldFile held(file, shares, hold);
            check(held.held(), name + ": the test could not hold the file");
            const mg::Status saved = mg::platform::saveAtomic(file, "new");
            check(saved.ok(), name + ": the save goes through after the hold" + (saved.ok() ? "" : ": " + saved.error().message));
            if constexpr (kHoldsBlock) check(Clock::now() >= held.until(), name + ": the hold really was in the way");
            held.wait();
            check(get(file) == (saved.ok() ? "new" : "old") && filesIn(root) == 1, name + ": one whole file, nothing left beside it");
        }
    for (const auto hold : {500ms, 2000ms}) {
        const std::string name = "reading, " + std::to_string(hold.count()) + " ms";
        put(file, "text");
        HeldFile held(file, Shares::Nothing, hold);
        const auto text = mg::platform::readLimited(file, 100);
        check(text.ok() && text.value() == "text", name + ": the text comes after the hold");
    }
    {
        put(file, "old");
        HeldFile held(file, Shares::Everything, 500ms);
        const mg::Status s = mg::platform::checkReplaceable(file);
        check(s.ok(), "the check before a save allows what the save itself can do");
    }
    {   // two programs, one after the other
        put(file, "old");
        HeldFile first(file, Shares::ReadWrite, 600ms), second(file, Shares::ReadWrite, 1500ms);
        const mg::Status s = mg::platform::saveAtomic(file, "new");
        check(s.ok(), "two holders in a row" + (s.ok() ? std::string() : ": " + s.error().message));
    }
    if constexpr (kHoldsBlock) {  // longer than the limit
        put(file, "old");
        HeldFile held(file, Shares::ReadWrite, 5000ms);
        const auto t = Clock::now();
        const mg::Status s = mg::platform::saveAtomic(file, "new");
        const long long ms = msSince(t);
        check(!s.ok() && s.error().code == "io.rename", "a long hold is refused");
        if (!s.ok()) {
            check(has(s.error().message, "record.json") && has(s.error().message, "another program has it open"),
                  "the text names the file and the reason: " + s.error().message);
        }
        check(ms >= 2000 && ms <= 4500, "about 2.5 s were tried, not " + std::to_string(ms) + " ms");
        check(get(file) == "old" && filesIn(root) == 1, "the old file is whole and nothing is left beside it");
    }
    if constexpr (kHoldsBlock) {  // a guard: the window's own thread
        // A save also creates, writes and flushes its new file, which a busy disk can stretch by seconds. So the same save of the same
        // held file is timed without any waiting, too: what the other one takes longer is the wait. The shortest of up to five each.
        // The file stays held until both are done, so both are refused.
        long long waiting = 0, plain = 0;
        for (int attempt = 0; attempt < 5 && (attempt == 0 || waiting - plain > 500); ++attempt) {
            put(file, "old");
            HeldFile held(file, Shares::ReadWrite, 60s);
            check(held.held(), "the test holds the file while the window saves");  // else a quick save would prove nothing
            const auto timedSave = [&] {
                const auto t = Clock::now();
                const mg::Status s = mg::platform::saveAtomic(file, "new");
                check(!s.ok() && s.error().code == "io.rename", "the window's save of a file that stays held is refused");
                return msSince(t);
            };
            long long took = 0, without = 0;
            std::thread window([&] {
                mg::jobs::registerUiThread();
                took = timedSave();
                {
                    const mg::platform::HeldFileWait none(0ms);
                    without = timedSave();
                }
                mg::jobs::unregisterUiThread();
            });
            window.join();
            waiting = attempt == 0 ? took : (std::min)(waiting, took);
            plain = attempt == 0 ? without : (std::min)(plain, without);
            held.release();
            check(get(file) == "old" && filesIn(root) == 1, "after the window's refused save the old file is whole and alone");
        }
        check(waiting >= 200, "the window's thread did wait a little: " + std::to_string(waiting) + " ms");
        check(waiting - plain <= 500, "the window's thread waited " + std::to_string(waiting - plain) + " ms (the save took " + std::to_string(waiting) +
                                          " ms, without waiting " + std::to_string(plain) + " ms)");
    }
    if constexpr (kHoldsBlock) {  // a busy machine: a try that began during the hold takes longer than the whole limit
        put(file, "text");
        HeldFile held(file, Shares::Nothing, 500ms);
        int tries = 0;
        const bool done = mg::platform::tryWhileHeld({file}, [&] {
            const bool open = get(file) == "text";
            if (++tries == 2) std::this_thread::sleep_for(3s);
            return open;
        });
        check(done && tries <= 3, "the hold ended during a slow try: one more try, not a refusal (" + std::to_string(tries) + " tries)");
    }
    if constexpr (kHoldsBlock) {  // and a file that stays held is still given up after one such try more
        put(file, "text");
        HeldFile held(file, Shares::Nothing, 60s);
        int tries = 0;
        const bool done = mg::platform::tryWhileHeld({file}, [&] {
            if (++tries == 2) std::this_thread::sleep_for(3s);
            return false;
        });
        check(!done && tries <= 3, "a hold that stays ends the tries (" + std::to_string(tries) + " tries)");
    }
    for (const int hold : {700, 4000}) {  // ruling 463: a folder's final rename may take the window's thread a second
        const fs::path made = root / (".made-" + std::to_string(hold)), named = root / ("named-" + std::to_string(hold));
        fs::create_directories(made);
        put(made / "copy.db", "copy");
        HeldFile held(made / "copy.db", Shares::Everything, std::chrono::milliseconds(hold));
        mg::Status s = mg::okStatus();
        long long ms = 0;
        std::thread window([&] {
            mg::jobs::registerUiThread();
            const auto t = Clock::now();
            s = mg::platform::renameFolder(made, named);
            ms = msSince(t);
            mg::jobs::unregisterUiThread();
        });
        window.join();
        const std::string name = "a folder with a file held for " + std::to_string(hold) + " ms, on the window's thread, after " + std::to_string(ms) + " ms";
        check(ms <= 1500, name);
        if (hold == 700 || !kHoldsBlock) check(s.ok() && get(named / "copy.db") == "copy", name + ": it has its name");
        else check(!s.ok() && has(s.error().message, "another program has copy.db open") && fs::exists(made) && !fs::exists(named), name + ": refused by name");
    }
    if constexpr (kHoldsBlock)  // a restore makes a folder inside its unfinished one
        for (const int hold : {500, 4000}) {
            const fs::path made = root / (".deep-" + std::to_string(hold)), named = root / ("deep-" + std::to_string(hold)), inner = fs::path("copies") / "one";
            fs::create_directories(made / inner);
            put(made / inner / "copy.db", "copy");
            HeldFile held(made / inner / "copy.db", Shares::Everything, std::chrono::milliseconds(hold));
            const mg::Status s = mg::platform::renameFolder(made, named);
            const std::string name = "a file two folders down, held for " + std::to_string(hold) + " ms" + (s.ok() ? "" : ": " + s.error().message);
            if (hold == 500) check(s.ok() && get(named / inner / "copy.db") == "copy", name);
            else check(!s.ok() && has(s.error().message, "another program has copy.db open") && !fs::exists(named), name);
        }
    // Holds that no look at the files shows: on a folder, or on a file by a program that reads only its attributes. "after a file": another
    // file is let go first, as when a second program comes while the first one is still reading.
    for (const char* which : {"itself", "inside", "by an unseen file", "by an unseen file, after a file"})
        for (const int hold : {500, 2000}) {
            const std::string name = std::string("a folder held ") + which + ", " + std::to_string(hold) + " ms";
            const fs::path made = root / (std::string(".dir-") + std::to_string(hold)), named = root / ("dir-" + std::to_string(hold));
            fs::remove_all(named);
            fs::create_directories(made / "copies");
            put(made / "copy.db", "copy");
            std::unique_ptr<HeldFile> before;
            if (has(which, "after")) before = std::make_unique<HeldFile>(made / "copy.db", Shares::Everything, std::chrono::milliseconds(hold / 2));
            const bool unseen = has(which, "unseen");
            put(made / "manifest.json", "manifest");
            HeldFile held(made / (unseen ? "manifest.json" : has(which, "inside") ? "copies" : ""), unseen ? Shares::Unseen : Shares::ReadWrite,
                          std::chrono::milliseconds(hold));
            check(held.held(), name + ": the test could not hold it");
            const mg::Status s = mg::platform::renameFolder(made, named);
            check(s.ok() && get(named / "copy.db") == "copy" && !fs::exists(made), name + ": it has its name after the hold" + (s.ok() ? "" : ": " + s.error().message + " (let go " + std::to_string(held.lateMs()) + " ms late)"));
            if constexpr (kHoldsBlock) check(Clock::now() >= held.until(), name + ": the hold really was in the way");
            held.wait();
            if (before) before->wait();
            fs::remove_all(made);
        }
    {
        put(file, "text");
        const auto free = mg::sha256File(mg::pathToUtf8(file));
        HeldFile held(file, Shares::Nothing, 500ms);
        const auto sum = mg::sha256File(mg::pathToUtf8(file));
        check(free.ok() && sum.ok() && sum.value() == free.value(), "the checksum of a held file comes after the hold");
    }
    {   // not a hold: answered at once, and no other program is blamed
        const auto quick = [&](const mg::Status& s, Clock::time_point t, const std::string& name) {
            check(!s.ok() && msSince(t) <= 500 && !has(s.ok() ? "" : s.error().message, "another program"), name);
        };
        fs::create_directories(root / "folder");
        auto t = Clock::now();
        quick(mg::platform::saveAtomic(root / "folder", "x"), t, "a folder in the file's place");
        t = Clock::now();
        const auto missing = mg::platform::readLimited(root / "none.json", 100);
        check(!missing.ok() && missing.error().code == "io.not_found" && msSince(t) <= 500, "a missing file");
        for (const char* name : {"taken", "from"}) {
            fs::create_directories(root / name);
            put(root / name / "inside", name);
        }
        t = Clock::now();
        quick(mg::platform::renameFolder(root / "from", root / "taken"), t, "a folder's new name is taken");
        check(get(root / "taken" / "inside") == "taken" && get(root / "from" / "inside") == "from", "both folders are as they were");
        t = Clock::now();
        quick(mg::platform::renameFolder(root / "nowhere", root / "new"), t, "a missing folder");
        t = Clock::now();
        const bool done = mg::platform::tryWhileHeld({root / "taken"}, [] { return false; });
        check(!done && msSince(t) <= 500, "a folder in the place of a file");
        if constexpr (kHoldsBlock) {
            put(file, "old");
            fs::permissions(file, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write, fs::perm_options::remove);
            t = Clock::now();
            quick(mg::platform::saveAtomic(file, "x"), t, "a read-only file");
            fs::permissions(file, fs::perms::owner_write, fs::perm_options::add);
        }
    }
    fs::remove_all(root);
    if (failures == 0) std::printf("held_file_check: OK\n");
    return failures == 0 ? 0 : 1;
}
