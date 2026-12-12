// MG-1150 test cell child (tests/evidence/ne6): stands in for a route cell. It writes a candidate file in its working
// folder (the workspace), optionally tries to open a path given by --try-read, and reports on stdout, in the form the
// ne6 driver merges into the cell's reads list: "read <path> <sha256>" for each file it read, "opened <path> ok|failed"
// for the --try-read attempt and "spy_sends 0" (the mock adapter makes no send). Standard library plus mg_core sha256.
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <thread>
#include <chrono>

int main(int argc, char** argv) {
    std::string tryRead, cellId = "cell";
    long sleepMs = 0;
    long long bookMicros = 0;  // MG-1151: stay alive this long after writing the candidate (stop and decoy cases)
    for (int i = 1; i + 1 < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--try-read") tryRead = argv[++i];
        else if (a == "--cell-id") cellId = argv[++i];
        else if (a == "--sleep-ms") sleepMs = std::atol(argv[++i]);
        else if (a == "--book-micros") bookMicros = std::atoll(argv[++i]);
    }
    // MG-1151: the driver passes the journal, the block reservation and a test kill point in the environment. With
    // --book-micros N the stub books one mock request inside the block (worst N, charged N/2; the mock adapter sends
    // nothing) and ends itself at the named point (before_reserve, after_reserve, after_dispatch, after_settle).
    const std::string killAt = mg::platform::getEnv("MG_NE6_KILL_AT").value_or("");
    if (killAt == "before_reserve") mg::platform::terminateNow(9);
    if (bookMicros > 0) {
        const auto journalPath = mg::platform::getEnv("MG_NE6_JOURNAL");
        const auto block = mg::platform::getEnv("MG_NE6_BLOCK_RESERVATION");
        if (!journalPath || !block) {
            std::cerr << "cell_stub: --book-micros needs MG_NE6_JOURNAL and MG_NE6_BLOCK_RESERVATION\n";
            return 3;
        }
        auto j = mg::ai::BudgetJournal::open(*journalPath);
        if (!j) {
            std::cerr << "cell_stub: " << j.error().code << "\n";
            return 3;
        }
        auto id = j.value().dispatchInBlock(*block, bookMicros);  // reserve and dispatch lines, flushed before the send
        if (!id) {
            std::cerr << "cell_stub: " << id.error().code << "\n";
            return 3;
        }
        if (killAt == "after_reserve") mg::platform::terminateNow(9);
        // (mock send: nothing leaves the process)
        if (killAt == "after_dispatch") mg::platform::terminateNow(9);
        if (!j.value().settle(id.value(), mg::ai::SettleOutcome::Charged, bookMicros / 2)) return 3;
        if (killAt == "after_settle") mg::platform::terminateNow(9);
    }
    const std::string candidate = "candidate of " + cellId + "\n";
    {
        std::ofstream out("candidate.mid", std::ios::binary);
        out << candidate;
    }
    if (!tryRead.empty()) {
        std::ifstream in(tryRead, std::ios::binary);
        if (in) {
            const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            std::cout << "read " << tryRead << " " << mg::sha256Hex(bytes) << "\n";
            std::cout << "opened " << tryRead << " ok\n";
        } else {
            std::cout << "opened " << tryRead << " failed\n";
        }
    }
    std::cout << "spy_sends 0\n";
    std::cout.flush();
    if (sleepMs > 0) std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs));
    return 0;
}
