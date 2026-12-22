// MG-2808 core.workspace_storage_status (Qt-free): the studio's storage sentence. Hand-written expected sentences for
// GB and MB, unknown space and nothing saved; the low warning strictly below the write guard's margin (at the margin
// none), naming the margin and what happens. Planted faults: comparing with <= or dropping the warning fails here.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/health.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ws;

MG_TEST_MAIN(workspace_storage_status_check) {
    const std::optional<SavedAt> v7 = SavedAt{7, "14:03"};
    auto a = describeStorage(12400000000ull, kDefaultMinFreeBytes, v7);
    CHECK(!a.low);
    CHECK(a.text == "Space: 12.4 GB free, last saved 14:03 (version 7)");
    CHECK(a.accessible == "Storage: Space: 12.4 GB free, last saved 14:03 (version 7)");
    auto b = describeStorage(512300000ull, kDefaultMinFreeBytes, SavedAt{8, "2026-12-20 09:15"});
    CHECK(b.text == "Space: 512.3 MB free, last saved 2026-12-20 09:15 (version 8)");
    auto c = describeStorage(std::nullopt, kDefaultMinFreeBytes, std::nullopt);
    CHECK(!c.low);
    CHECK(c.text == "Space: free space unknown, nothing saved yet");

    // Below the margin (64 MiB = 67108864 bytes): warned, with the margin and the consequence.
    auto d = describeStorage(40000000ull, kDefaultMinFreeBytes, v7);
    CHECK(d.low);
    CHECK(d.text == "Low space: 40.0 MB free (needs 64.0 MiB); saving will stop until space is freed. Last saved 14:03 (version 7)");
    auto e = describeStorage(40000000ull, kDefaultMinFreeBytes, std::nullopt);
    CHECK(e.text.find("Nothing saved yet") != std::string::npos);
    // At the margin the guard still saves: no warning. One byte below: warning.
    CHECK(!describeStorage(kDefaultMinFreeBytes, kDefaultMinFreeBytes, v7).low);
    CHECK(describeStorage(kDefaultMinFreeBytes - 1, kDefaultMinFreeBytes, v7).low);
    // Another margin is honoured (not the default hard-coded).
    CHECK(describeStorage(100000000ull, 200ull * 1024 * 1024, v7).low);
    CHECK(describeStorage(100000000ull, 200ull * 1024 * 1024, v7).text.find("(needs 200.0 MiB)") != std::string::npos);
    std::printf("workspace_storage_status_check: OK\n");
    return 0;
}
