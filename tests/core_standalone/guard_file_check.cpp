// MG-4833 Qt-free check: the shared reader for files that guard money, a consent or an approval. A file that was never there, one
// that reads, one that does not (damaged, too large, a folder) and one that is gone are told apart; nothing is written by looking;
// a kept file is renamed byte for byte and replaces nothing; a decision is on the disk before the program goes on.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/guard_file.h"
#include "midigenesis/core/json.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;
using guard::State;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
void writeFile(const fs::path& p, const std::string& s) { std::ofstream(p, std::ios::binary) << s; }
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
std::string damaged(const std::string& text) { return Json::parse(text).ok() ? "" : "it is damaged"; }
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
}  // namespace

MG_TEST_MAIN(guard_file_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_guard_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    const fs::path file = root / "cost.json";
    int asked = 0;
    const auto used = [&] { ++asked; return true; };
    const auto unused = [&] { ++asked; return false; };

    // Missing: a first start, or gone when other records show it.
    check(guard::look(file, 100).state == State::Never && guard::look(file, 100, unused).state == State::Never, "never there: a first start");
    const auto gone = guard::look(file, 100, used);
    check(gone.state == State::Gone && !gone.usable(), "missing although it was used: gone");
    const std::string goneText = guard::sentence(gone, file, "the cost record");
    check(has(goneText, pathToUtf8(fs::path(file).make_preferred())) && has(goneText, "is missing"), "the sentence names the path: " + goneText);

    // There: read whole, or unreadable with its reason. The other records are not asked.
    asked = 0;
    writeFile(file, "{\"a\":1}");
    const auto good = guard::look(file, 100, used, damaged);
    check(good.state == State::Readable && good.text == "{\"a\":1}" && guard::sentence(good, file, "x").empty(), "a good file is read whole");
    writeFile(file, "{\"a\":");
    const auto bad = guard::look(file, 100, used, damaged);
    check(bad.state == State::Unreadable && bad.reason == "it is damaged" && bad.text.empty(), "a damaged file is unreadable");
    check(has(guard::sentence(bad, file, "the cost record"), "can't be read (it is damaged)"), "the sentence gives the reason");
    check(guard::look(file, 3, used).reason == "it is too large", "a file over the limit is unreadable");
    check(guard::look(root, 100, used).state == State::Unreadable, "a folder in its place is unreadable, not a first start");
    writeFile(root / "empty.json", "");
    check(guard::look(root / "empty.json", 100, used, damaged).state == State::Unreadable, "an empty file is not a first start");
    check(asked == 0, "a file that is there decides alone");
    check(readFile(file) == "{\"a\":" && !fs::exists(guard::decisionsFile(file)), "looking writes nothing");

    // Kept aside: the bytes stay, no kept copy is replaced, also with several programs at it.
    const auto first = guard::keepAside(file);
    check(first.ok() && !fs::exists(file) && readFile(first.value()) == "{\"a\":", "the file is kept under another name");
    writeFile(file, "second");
    const auto second = guard::keepAside(file);
    check(second.ok() && second.value() != first.value() && readFile(first.value()) == "{\"a\":" && readFile(second.value()) == "second",
          "a second kept file replaces nothing");
    check(!guard::keepAside(file).ok(), "nothing there: refused");
    std::vector<std::thread> threads;
    std::atomic<int> kept{0};
    for (int i = 0; i < 8; ++i)
        threads.emplace_back([&, i] {
            const fs::path mine = root / ("part-" + std::to_string(i));
            fs::create_directories(mine);
            writeFile(mine / "x", std::to_string(i));
            kept += guard::keepAside(mine / "x").ok() ? 1 : 0;
            (void)guard::recordDecision(file, "start_new", Json(JsonObject{{"n", Json(i)}}), 1800000000 + i);
        });
    for (auto& t : threads) t.join();
    check(kept == 8, "every file is kept");

    // Decisions: one line each, whole.
    std::ifstream in(guard::decisionsFile(file));
    std::set<std::int64_t> seen;
    for (std::string line; std::getline(in, line);) {
        const auto j = Json::parse(line);
        check(j.ok() && j.value()["schema"].asString() == "mg.guard_decision/1" && j.value()["file"].asString() == "cost.json" &&
                  j.value()["decision"].asString() == "start_new", "a decision line names the file and the decision");
        if (j.ok()) seen.insert(j.value()["details"]["n"].asInt());
    }
    check(seen.size() == 8, "no decision is lost");
    writeFile(root / "blocked", "x");
    check(!guard::recordDecision(root / "blocked" / "cost.json", "start_new", Json(), 1).ok(), "a decision that cannot be saved is refused");

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("guard_file_check: OK\n");
    return failures == 0 ? 0 : 1;
}
