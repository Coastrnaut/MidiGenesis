// Qt-free regression check for chore F6-1 and MG-1031 (every preset including core-only, every platform): redactText
// never crashes on long input, never lets the private part through and is fast. Before MG-1031 the std::regex passes
// recursed once per character on libstdc++/libc++ (a stack overflow on Linux) and took about 150 s per 200,000
// characters with MSVC; the boundary secret scanner is linear. Runs over 256 bytes become [long token] on every
// platform; text over 8 MiB is withheld. Two cases run on a secondary thread (macOS gives those a 512 KiB stack), so the
// result does not depend on the caller's stack.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/secret_scan.h"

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
        CHECK(has(out, "[long token]"));
    }
    progress(2);
    // 2. A JSON credential whose value is 200,000 characters of short words (no long run), on a thread.
    {
        std::string value;
        while (value.size() < 200000) value += "word ";
        const std::string out = onThread("{\"password\": \"" + value + "\"}");
        CHECK(!has(out, "word word"));
        CHECK(out == "{\"password\": \"[secret]\"}");
    }
    progress(3);
    // 3. A home path of 200,000 characters joined by commas (commas end a run but not a path).
    {
        std::string path = " /home/";
        while (path.size() < 200000) path += "a,";
        const std::string out = redactText(path, PrivacyPolicy{});
        CHECK(!has(out, "a,a,a"));
        CHECK(out == " [path]");
    }
    progress(4);
    // 4. 1.2 MB of short words before an e-mail address: redacted on every platform (MG-1031; the MSVC regex took past
    // the 600 s timeout here, windows-ci 48192522761).
    {
        std::string text;
        while (text.size() < 1200000) text += "ab ";
        const std::string out = redactText(text + "mail someone" + "@" + "example.com", PrivacyPolicy{});
        CHECK(!has(out, "example.com"));
        CHECK(has(out, "[email]"));
    }
    progress(5);
    // 5. Short input keeps its exact redaction.
    CHECK(redactText("mail a.b@example.com now", PrivacyPolicy{}) == "mail [email] now");
    progress(6);
    // 6. 1.2 MB with a fake key at the start, a fake bearer token in the middle and a JSON password and an e-mail
    // address at the end: all replaced, in under 2 s in Release.
    {
        const std::string key = std::string("sk-") + "ant-" + "FAKEfake0123";
        std::string text = key + " ";
        while (text.size() < 600000) text += "la la ";
        text += "Authorization: Bearer FAKEtok12345 ";
        while (text.size() < 1200000) text += "la la ";
        text += "{\"password\": \"pwFAKE77\"} mail someone" + std::string("@") + "example.com";
        const auto t0 = std::chrono::steady_clock::now();
        const std::string out = redactText(text, PrivacyPolicy{});
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::fprintf(stderr, "redaction_long_input_check: case 6 (1.2 MB) took %.3f s\n", s);
        CHECK(!has(out, key) && !has(out, "FAKEtok12345") && !has(out, "pwFAKE77") && !has(out, "example.com"));
        CHECK(has(out, "\"password\": \"[secret]\""));
#ifdef NDEBUG
        CHECK(s < 2.0);
#endif
    }
    progress(7);
    // 7. One byte over the 8 MiB limit: the withheld text and exactly one secret.
    {
        RedactionReport r;
        const std::string out = redactText(std::string(mg::ai::secretscan::kMaxRedactBytes + 1, 'a'), PrivacyPolicy{}, &r);
        CHECK(out == kWithheld);
        CHECK(r.secrets == 1 && r.total() == 1);
    }
    progress(8);
    // 8. MG-5320: 400,000 backslashes, alone, before a quote mark, after a private form and as escaped quote marks; no quadratic scan.
    {
        const std::string slashes(400000, '\\');
        std::string quotes, breaks, runs;  // runs stay below the long-run limit
        while (quotes.size() < 400000) quotes += "\\\"";
        while (breaks.size() < 400000) breaks += "\\n";
        while (runs.size() < 400000) runs += "Bearer" + std::string(200, '\\') + "n ";
        const auto t0 = std::chrono::steady_clock::now();
        for (const std::string& text : {slashes, slashes + "\"", "Bearer" + slashes + "n", "x\\\\host" + slashes + "\"", quotes, breaks, runs,
                                        "\\\"password\\\"" + breaks + ": " + quotes, "/ho" "me/quint/" + quotes})
            CHECK(!has(redactText(text, PrivacyPolicy{}), "quint"));
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::fprintf(stderr, "redaction_long_input_check: case 8 (backslashes) took %.3f s\n", s);
#ifdef NDEBUG
        CHECK(s < 4.0);
#endif
    }
    const double total = std::chrono::duration<double>(std::chrono::steady_clock::now() - kStart).count();
    std::fprintf(stderr, "redaction_long_input_check: total %.3f s\n", total);
#ifdef NDEBUG
    CHECK(total < 30.0);
#endif
    std::puts("redaction_long_input_check: OK");
    return 0;
}
