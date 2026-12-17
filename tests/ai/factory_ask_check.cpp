// MG-3665: the batch request parser (contracts/ask-for-n-contract.md sentence table), the pilot size and the run
// folder name. Qt-free; nothing is planned or sent.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/factory_ask.h"

using namespace mg;
using namespace mg::ai;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

std::optional<BatchRequest> batch(const char* s) {
    auto r = parseBatchRequest(s);
    if (!r) return std::nullopt;
    return r.value();
}

void contractRows() {
    auto a = batch("make 12 funk songs");
    EXPECT(a && a->count == 12 && a->profile == "funk" && a->note.empty() && a->sentence == "make 12 funk songs");
    auto b = batch("twelve industrial songs with a long intro");
    EXPECT(b && b->count == 12 && b->profile == "industrial_metal" && b->note == "with a long intro");
    auto c = batch("make 3 funk songs");
    EXPECT(c && c->count == 3 && pilotSize(c->count) == 3);
    EXPECT(!batch("a funk song at 104 BPM"));  // no count before a kind: a single Create
    auto d = parseBatchRequest("make 2000 funk songs");
    EXPECT(!d && d.error().code == "factory.ask.count");
    auto z = parseBatchRequest("make 0 funk songs");
    EXPECT(!z && z.error().code == "factory.ask.count");
}

void wordingRows() {
    auto a = batch("Please write me 5 Funky songs, brighter horns.");
    EXPECT(a && a->count == 5 && a->profile == "funk" && a->note == "brighter horns.");
    auto b = batch("give me 20 industrial metal songs");
    EXPECT(b && b->count == 20 && b->profile == "industrial_metal" && b->note.empty());
    auto c = batch("make 12 new funk songs");  // one word between the count and the kind
    EXPECT(c && c->count == 12 && c->note == "new");
    auto e = batch("slow 8 funk song");
    EXPECT(e && e->count == 8 && e->note == "slow");
    EXPECT(!batch("make 12 jazz songs"));  // a kind the factory does not know
    EXPECT(!batch("make some funk songs"));
    EXPECT(!batch(""));
    auto big = batch("make 1000 funk songs");
    EXPECT(big && big->count == 1000);
    // Injected kinds are used as given.
    auto k = parseBatchRequest("make 7 polka songs", {BatchKind{"polka", {"polka"}}});
    EXPECT(k && k.value() && k.value()->profile == "polka");
}

void pilotAndFolder() {
    EXPECT(pilotSize(12) == 4 && pilotSize(4) == 4 && pilotSize(1) == 1);
    EXPECT(runFolderName(0, "funk", 12) == "19700101-000000-funk-12");
    EXPECT(runFolderName(1'797'512'130, "funk", 12) == "20261217-125530-funk-12");
    EXPECT(runFolderName(951'782'400, "industrial_metal", 3) == "20000229-000000-industrial_metal-3");
}
}  // namespace

MG_TEST_MAIN_ARGS(factory_ask_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which != "all") {
        std::printf("usage: factory_ask_check all\n");
        return 2;
    }
    contractRows();
    wordingRows();
    pilotAndFolder();
    if (g_fail) return 1;
    std::printf("factory_ask_check: OK (all)\n");
    return 0;
}
