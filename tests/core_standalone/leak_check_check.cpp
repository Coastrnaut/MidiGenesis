// MG-1080 record text bounds and leak check (Qt-free). One program, cases chosen by argv[1]:
//   bounds  boundedRedacted: a secret straddling the bound is redacted before the cut, a multi-byte character at the cut
//           is never split, empty and secret-only text, a 9 MB text stays the withheld marker
//   scan    scanText: each kind (secret, email, path, listed session secret) found with its line, clean text 0
//           findings, a key inside a JSON string and an invisible-split key found, the value itself never in a finding
// Every planted value is fake and built by concatenation at run time. Nothing is read from disk and nothing is sent.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/record_text.h"

namespace {

using namespace mg;
int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_fail;
        std::printf("FAIL %s\n", what.c_str());
    }
}
std::string fakeKey() { return std::string("sk-") + "ant-" + "fake1080" + std::string(40, 'Q'); }
std::string fakeMail() { return std::string("planted.person") + "@" + "example.invalid"; }
std::string fakePath() { return std::string("C:") + "\\Users\\plantedname\\Music\\song.mgproj"; }
bool validUtf8(const std::string& s) {
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const std::size_t n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (n == 0 || i + n > s.size()) return false;
        for (std::size_t k = 1; k < n; ++k)
            if ((static_cast<unsigned char>(s[i + k]) & 0xC0) != 0x80) return false;
        i += n;
    }
    return true;
}

void boundsCase() {
    // A key whose first byte sits at 390: redacted before the 400-byte cut, nothing of it left.
    const std::string straddle = std::string(390, 'a') + fakeKey() + " tail";
    const std::string b = ai::boundedRedacted(straddle, ai::kRecordMessageBytes);
    expect(b.size() <= ai::kRecordMessageBytes, "bounded to 400 bytes");
    expect(b.find("sk-ant") == std::string::npos && b.find("QQQQ") == std::string::npos, "no part of the straddling key");
    // A three-byte character across the cut.
    std::string filler;  // short words: a run over 256 bytes would become [long token]
    while (filler.size() < 399) filler += filler.size() % 8 == 7 ? ' ' : 'b';
    const std::string multi = filler + "\xE2\x82\xAC" + "rest";
    const std::string m = ai::boundedRedacted(multi, ai::kRecordMessageBytes);
    expect(m.size() == 399 && validUtf8(m), "cut before a split character");
    expect(ai::boundedRedacted("", ai::kRecordMessageBytes).empty(), "empty stays empty");
    const std::string only = ai::boundedRedacted(fakeKey(), ai::kRecordIdBytes);
    expect(only.find("sk-ant") == std::string::npos && only.find("[secret]") != std::string::npos, "secret-only text");
    const std::string huge = ai::boundedRedacted(std::string(9u * 1024u * 1024u, 'x') + fakeKey(), ai::kRecordMessageBytes);
    expect(huge.find("withheld") != std::string::npos && huge.find("sk-ant") == std::string::npos, "9 MB text withheld");
}

void scanCase() {
    const std::string listed = std::string("planted-session-") + "value-1080";
    const std::string text = "clean line\nkey " + fakeKey() + "\nmail " + fakeMail() + "\nfile " + fakePath() + "\nlisted " + listed + "\n";
    const auto f = ai::scanText(text, {listed});
    auto has = [&](std::size_t line, const char* kind) {
        for (const auto& x : f)
            if (x.line == line && x.kind == kind) return true;
        return false;
    };
    expect(has(2, "secret"), "key found on line 2");
    expect(has(3, "email"), "e-mail found on line 3");
    expect(has(4, "path"), "path found on line 4");
    expect(has(5, "secret"), "listed session secret found on line 5");
    expect(!has(1, "secret") && !has(1, "email") && !has(1, "path"), "clean line has no finding");
    expect(ai::scanText("tempo 120, key D major, C/G and 4/4\n[secret] [email] [path]", {}).empty(), "clean text and placeholders: 0");
    // Escaped and invisible-split forms (the boundary scanner's Unicode and escape rules).
    const std::string inJson = std::string("{\"note\":\"sk-") + "ant-fake1080" + std::string(40, 'Q') + "\"}";
    expect(!ai::scanText(inJson, {}).empty(), "key inside a JSON string found");
    const std::string split = std::string("sk-") + "\xE2\x80\x8B" + "ant-fake1080" + std::string(40, 'Q');
    expect(!ai::scanText(split, {}).empty(), "invisible-split key found");
}

}  // namespace

MG_TEST_MAIN_ARGS(leak_check_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "bounds") boundsCase();
    else if (which == "scan") scanCase();
    else {
        std::printf("usage: leak_check_check bounds|scan\n");
        return 2;
    }
    if (g_fail) return 1;
    std::printf("leak_check_check: OK (%s)\n", which.c_str());
    return 0;
}
