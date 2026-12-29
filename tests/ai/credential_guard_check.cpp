// MG-4741: which stored keys a test run may use (Qt-free). The stores are stand-ins that count calls and the keys are
// invented: nothing here can reach a real store, also not with a planted fault.
//   mg_core_tests credential_guard_check <path of src/cli_ws/studio_host.cpp>
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>

#include "midigenesis/ai/credential_guard.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/platform.h"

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

const std::string kKey = "sk-ant-test-FAKE-0123456789abcdefghij-mg4741";
constexpr const char* kRing = "MidiGenesis/claude-api-key/ring/";

class CountingVault : public KeyVault {
public:
    std::map<std::string, std::string> items;
    mutable int calls = 0;
    Status put(const std::string& label, const std::string& secret) override {
        ++calls;
        items[label] = secret;
        return okStatus();
    }
    Result<bool> remove(const std::string& label) override {
        ++calls;
        return items.erase(label) > 0;
    }
    bool has(const std::string& label) const override {
        ++calls;
        return items.count(label) > 0;
    }
    Result<bool> stored(const std::string& label) const override {
        ++calls;
        if (cannotSay) return Result<bool>::fail("cred.read_failed", "the store could not be asked");
        return items.count(label) > 0 || damaged.count(label) > 0;
    }
    std::set<std::string> damaged;  // something is stored, but no usable key
    bool cannotSay = false;
    bool holdsSecret(const std::string& label, const std::string& secret) const override {
        ++calls;
        const auto it = items.find(label);
        return it != items.end() && it->second == secret;
    }
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {
        ++calls;
        const auto it = items.find(label);
        if (it == items.end()) return std::nullopt;
        return keyHasMark(it->second, mark);
    }
};

void ruleCase() {
    EXPECT(noLiveCalls());  // CTest sets the variable for every test
    for (const char* test : {"MidiGenesis/test/a", "MidiGenesis/test/mg172-0123", "MidiGenesis/test/ring/main"}) {
        EXPECT(isTestCredentialTarget(test));
        EXPECT(!credentialRefusal(test));
    }
    // The studio's own targets, and names that only look like test names.
    for (const char* other : {"MidiGenesis/claude-api-key", "MidiGenesis/claude-api-key/ring/main", "MidiGenesis/compatible-token/127.0.0.1:1234",
                              "", "MidiGenesis/test/", "MidiGenesis/test", "MidiGenesis/test-mg172-0123", "midigenesis/test/a", "MidiGenesis/TEST/a",
                              " MidiGenesis/test/a", "Other/MidiGenesis/test/a", "MidiGenesis\\test\\a"}) {
        EXPECT(!isTestCredentialTarget(other));
        const auto r = credentialRefusal(other);
        EXPECT(r && r->code == "cred.live_refused" && r->message.find("MG_NO_LIVE_CALLS=1") != std::string::npos);
        if (r && *other) EXPECT(r->message.find("claude-api-key") == std::string::npos && r->message.find("compatible-token") == std::string::npos);
    }
}

void keyRingCase() {
    auto real = std::make_shared<CountingVault>();
    real->items["main"] = kKey;  // stands for the person's key
    auto ring = guardedKeyVault(real, kRing);
    EXPECT(!ring->has("main"));
    EXPECT(!ring->holdsSecret("main", kKey));
    EXPECT(ring->stored("main").ok() && !ring->stored("main").value());  // MG-4683: as for a read, nothing stored
    EXPECT(!ring->holdsMarked("main", makeKeyMark(kKey)).has_value());
    EXPECT(ring->stored("").error().code == validateKeyLabel("").error().code);
    const auto put = ring->put("main", kKey);
    EXPECT(!put.ok() && put.error().code == "cred.live_refused" && put.error().message.find(kKey) == std::string::npos);
    const auto removed = ring->remove("main");
    EXPECT(!removed.ok() && removed.error().code == "cred.live_refused");
    // A malformed label or key keeps its own code.
    EXPECT(ring->put("", kKey).error().code == validateKeyLabel("").error().code);
    EXPECT(ring->put("main", "").error().code == validateKeySecret("").error().code);
    EXPECT(ring->remove("").error().code == validateKeyLabel("").error().code);
    EXPECT(real->calls == 0 && real->items.size() == 1);

    auto test = std::make_shared<CountingVault>();
    auto testRing = guardedKeyVault(test, "MidiGenesis/test/mg4741/");
    EXPECT(testRing->put("main", kKey).ok() && testRing->has("main") && testRing->holdsSecret("main", kKey));
    EXPECT(testRing->remove("main").ok() && !testRing->has("main"));
    EXPECT(test->calls == 5);
    // MG-4683: "is anything stored" is the store's own answer: a damaged value counts, and a store that can't say is an error.
    test->damaged.insert("bad");
    EXPECT(!testRing->has("bad") && testRing->stored("bad").ok() && testRing->stored("bad").value());
    // MG-4683: the comparison with an entry's check value reaches the store too; without it a removal could not compare.
    test->items["marked"] = kKey;
    EXPECT(testRing->holdsMarked("marked", makeKeyMark(kKey)) == std::optional<bool>(true));
    EXPECT(testRing->holdsMarked("marked", makeKeyMark(kKey + "x")) == std::optional<bool>(false));
    EXPECT(!testRing->holdsMarked("nothing", makeKeyMark(kKey)).has_value());
    test->cannotSay = true;
    EXPECT(!testRing->stored("bad").ok() && testRing->stored("bad").error().code == "cred.read_failed");

    EXPECT(!defaultKeyRingRecordAllowed(kRing) && defaultKeyRingRecordAllowed("MidiGenesis/test/mg4741/"));

    // Without the variable every call goes on as before.
    platform::unsetEnv(kNoLiveCallsVariable);
    EXPECT(ring->has("main") && ring->holdsSecret("main", kKey) && ring->put("two", kKey).ok() && ring->remove("two").ok());
    EXPECT(real->calls == 4);
    EXPECT(defaultKeyRingRecordAllowed(kRing));
    platform::setEnv(kNoLiveCallsVariable, "1");
}

// The command-line host cannot be run against its real store in a test, so its source is read: each store that reaches
// the operating system is created inside the guard.
void hostCase(const char* path) {
    std::ifstream in(path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    for (const std::string store : {"Win32KeyVault", "MacKeyVault"}) {
        const std::string made = "std::make_shared<" + store + ">(";
        int all = 0, guarded = 0;
        for (auto at = text.find(made); at != std::string::npos; at = text.find(made, at + 1)) {
            ++all;
            const std::string before = "ai::guardedKeyVault(";
            if (at >= before.size() && text.compare(at - before.size(), before.size(), before) == 0) ++guarded;
        }
        EXPECT(all == 1 && guarded == all);
    }
    // The default record of caps, spend and terms: one question on Windows, one on macOS.
    int asked = 0;
    for (auto at = text.find("ai::defaultKeyRingRecordAllowed("); at != std::string::npos; at = text.find("ai::defaultKeyRingRecordAllowed(", at + 1)) ++asked;
    EXPECT(asked == 2);
}
}  // namespace

MG_TEST_MAIN_ARGS(credential_guard_check, int argc, char** argv) {
    ruleCase();
    keyRingCase();
    EXPECT(argc == 2);
    if (argc == 2) hostCase(argv[1]);
    if (g_fail) return 1;
    std::printf("credential_guard_check: OK\n");
    return 0;
}
