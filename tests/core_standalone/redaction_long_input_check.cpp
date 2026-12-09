// Qt-free regression check for chore F6-1 (every preset including core-only, every platform): redactText never
// crashes on long input and never lets the private part through. libstdc++ and libc++ std::regex recurse once per
// matched character, so before F6-1 a 50,000-character run overflowed the stack on Linux (test_context_minimization
// crashed). The input is redacted in place, shortened ([long token]) or withheld as a whole; any of the three is
// acceptable here, a crash or a leak is not. Two cases run on a secondary thread (macOS gives those a 512 KiB stack),
// so the result does not depend on the caller's stack.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/platform.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::ai;

namespace {
const std::string kWithheld = "[text withheld: it could not be checked for private data]";
bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }

// Progress on stderr (case number and elapsed time), so a timeout names the case that did not finish (windows-ci
// MSVC 19.44 timed out here at 600 s while 19.51 finishes in 0.3 s).
const auto kStart = std::chrono::steady_clock::now();
void progress(int n) {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - kStart).count();
    std::fprintf(stderr, "redaction_long_input_check: case %d starts at %lld ms\n", n, static_cast<long long>(ms));
    std::fflush(stderr);
}

std::string onThread(const std::string& in) {
    std::string out;
    std::thread t([&] { out = redactText(in, PrivacyPolicy{}); });
    t.join();
    return out;
}
}  // namespace

MG_TEST_MAIN(redaction_long_input_check) {
    progress(1);
    // 1. One 50,000-character run before an e-mail address (the crash of test_context_minimization), on a thread.
    {
        const std::string out = onThread(std::string(50000, 'x') + " mail someone" + "@" + "example.com");
        CHECK(!has(out, "example.com"));
        CHECK(has(out, "[email]"));
    }
    progress(2);
    // 2. A JSON credential whose value is 200,000 characters of short words (no long run), on a thread.
    {
        std::string value;
        while (value.size() < 200000) value += "word ";
        const std::string out = onThread("{\"password\": \"" + value + "\"}");
        CHECK(!has(out, "word word"));
        CHECK(out == kWithheld || has(out, "\"[secret]\""));
    }
    progress(3);
    // 3. A home path of 200,000 characters joined by commas (commas end a run but not a path).
    {
        std::string path = " /home/";
        while (path.size() < 200000) path += "a,";
        const std::string out = redactText(path, PrivacyPolicy{});
        CHECK(!has(out, "a,a,a"));
        CHECK(out == kWithheld || has(out, "[path]"));
    }
    progress(4);
    // 4. Text past the POSIX bound for one regex attempt (1 Mi characters): withheld there. Only where that bound
    // exists (kRegexBoundsItsComplexity false): the MSVC engine has no size bound and redacts the whole text, which
    // took past the 600 s timeout on the windows-ci runners (case 3, 200,000 characters, already took 150 s there;
    // windows-ci 48192522761). The Windows long-input behaviour stays covered by cases 1-3.
    if constexpr (!mg::platform::kRegexBoundsItsComplexity) {
        std::string text;
        while (text.size() < 1200000) text += "ab ";
        const std::string out = redactText(text + "mail someone" + "@" + "example.com", PrivacyPolicy{});
        CHECK(!has(out, "example.com"));
        CHECK(out == kWithheld || has(out, "[email]"));
    }
    progress(5);
    // 5. Short input keeps its exact redaction.
    CHECK(redactText("mail a.b@example.com now", PrivacyPolicy{}) == "mail [email] now");
    std::puts("redaction_long_input_check: OK");
    return 0;
}
