// MG-4741: with MG_NO_LIVE_CALLS=1 and no test prefix, the key commands have no default record of caps, spend and terms, so a
// test that forgets --ledger can't change the person's. The place where the record would be is a planted folder here, also
// for a planted fault, and none of the commands below stores, reads or removes a key.
//   mg_core_tests key_record_check <midigenesis_ws> <work dir>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_fail;
}
std::string bytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
}  // namespace

MG_TEST_MAIN_ARGS(key_record_check, int argc, char** argv) {
    if (argc != 3 || !ai::noLiveCalls()) {
        std::printf("usage: key_record_check <midigenesis_ws> <work dir>, with MG_NO_LIVE_CALLS=1\n");
        return 2;
    }
    const fs::path work = pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(work, ec);
    ai::KeyRingLedger ledger;
    expect(ai::addKey(ledger, "k1", 7'000'000).ok(), "the planted record");
    const fs::path other = work / "other.json";
    // Where the studio keeps its record on Windows and on macOS, below the planted folder.
    const std::vector<fs::path> records{work / "MidiGenesis" / "MidiGenesis Studio" / "keyring-ledger.json",
                                        work / "Library" / "Application Support" / "MidiGenesis" / "MidiGenesis Studio" / "keyring-ledger.json"};
    for (const auto& p : records) expect(ai::saveKeyRingLedger(pathToUtf8(p), ledger).ok(), "save the planted record");
    expect(ai::saveKeyRingLedger(pathToUtf8(other), ledger).ok(), "save the other record");
    const std::string before = bytes(records[0]);

    platform::BoundedOptions o;
    o.cwd = work;
    o.env = {{"LOCALAPPDATA", pathToUtf8(work)}, {"HOME", pathToUtf8(work)}, {"MIDIGENESIS_KEYRING_TEST_PREFIX", ""}, {"MIDIGENESIS_KEYRING_TEST_LEDGER", ""}};
    const std::vector<std::string> caps{"studio", "keys", "caps", "k1", "--cap-usd", "5", "--json"};
    const std::vector<std::string> terms{"studio", "keys", "terms", "k1", "--version", "v1", "--source", "planted", "--json"};
    // Not `keys list`: it asks the key store about each label, which a planted fault must never do.
    for (const auto& args : {caps, terms}) {
        const auto r = platform::runBounded(argv[1], args, o);
        expect(r.kind == platform::RunKind::Exited && r.exitCode.value_or(0) != 0 && (r.out + r.err).find("studio.host.no_key_store") != std::string::npos,
               "keys " + args[2] + " without --ledger is refused: " + r.out + r.err + r.message);
    }
    for (const auto& p : records) expect(bytes(p) == before, "the planted record keeps its bytes: " + pathToUtf8(p));
#if defined(_WIN32) || defined(__APPLE__)  // elsewhere the key commands need a test prefix
    auto named = caps;
    named.insert(named.end() - 1, {"--ledger", pathToUtf8(other)});
    const auto r = platform::runBounded(argv[1], named, o);
    expect(r.exitCode.value_or(1) == 0 && bytes(other) != before, "a record named with --ledger is still changed: " + r.out + r.err);
#endif
    if (g_fail) return 1;
    std::printf("key_record_check: OK\n");
    return 0;
}
