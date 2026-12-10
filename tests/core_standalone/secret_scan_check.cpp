// MG-1031 boundary secret scanner checks (Qt-free, every preset). One program, four cases chosen by argv[1]:
//   golden       boundary table of the free-text profile (redactText) and the spec's edge cases, four threads at once
//   unicode      invisible characters, Unicode spaces, full-width separators, escaped and unterminated JSON, safe text
//   adversarial  inputs of 1 MB and more built to defeat a naive scanner: each finishes in under 2 s (Release)
//   mask         the Connect (redactKey) and Credential (redactSecrets) profiles
// Expected outputs are written by hand. All values are fake and built by concatenation; no key file is read.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/secret_scan.h"

namespace {

using mg::ai::PrivacyPolicy;
using mg::ai::RedactionReport;
namespace ss = mg::ai::secretscan;

const std::string kAnt = std::string("sk-") + "ant-";
const std::string kAntKey = kAnt + "FAKEfake0123";
const std::string kZw = "\xE2\x80\x8B";
// MG-1031b planted fake keys, built from parts (obviously fake bodies).
const std::string kGhBody = "FAKEfake0000000000000000";                   // 24 letters and digits
const std::string kAkia = std::string("AK") + "IA" + "FAKEFAKE00000000";  // AKIA + 16
const std::string kSlackBody = "FAKE-fake-000";                             // 13
const std::string kSkBody = "FAKEfake000000000000000";                      // 23
std::string gh(char t) { return std::string("gh") + t + "_" + kGhBody; }
std::string slack(char t) { return std::string("xo") + "x" + t + "-" + kSlackBody; }
const std::string kSk = std::string("sk") + "-" + kSkBody;
const std::string kNbsp = "\xC2\xA0";
const std::string kWithheld = "[text withheld: it could not be checked for private data]";

int failures = 0;

std::string show(const std::string& s) {
    std::string o;
    for (const char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c < 0x20 || c >= 0x7f) {
            char b[8];
            std::snprintf(b, sizeof b, "\\x%02X", c);
            o += b;
        } else {
            o += ch;
        }
    }
    return o.size() > 300 ? o.substr(0, 300) + "..." : o;
}

void expect(const char* what, const std::string& got, const std::string& want) {
    if (got == want) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s:\n  got  '%s'\n  want '%s'\n", what, show(got).c_str(), show(want).c_str());
}
void expectTrue(const char* what, bool ok) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s\n", what);
}

std::string redact(const std::string& in, RedactionReport* r = nullptr) { return mg::ai::redactText(in, PrivacyPolicy{}, r); }

struct Row {
    const char* name;
    std::string in, out;
};

int golden() {
    const std::vector<Row> rows = {
        {"empty", "", ""},
        {"placeholders only", "[secret] [email] [path] [long token]", "[secret] [email] [path] [long token]"},
        {"key at start", kAntKey + " x", "[secret] x"},
        {"key at end", "x " + kAntKey, "x [secret]"},
        {"key in parens", "(" + kAntKey + ")", "([secret])"},
        {"key before comma", kAntKey + ",", "[secret],"},
        {"key before semicolon", kAntKey + ";", "[secret];"},
        {"key in double quotes", "\"" + kAntKey + "\"", "\"[secret]\""},
        {"key in single quotes", "'" + kAntKey + "'", "'[secret]'"},
        {"key in braces", "{" + kAntKey + "}", "{[secret]}"},
        {"key after ::", "a::" + kAntKey, "a::[secret]"},
        {"key after ==", "k==" + kAntKey, "k==[secret]"},
        {"key after spaces", "x   " + kAntKey, "x   [secret]"},
        {"task-antenna", "task-antenna", "task-antenna"},
        {"sk-antique", "sk-antique", "sk-antique"},
        {"short sk-ant-", kAnt + "x", kAnt + "x"},
        // MG-1031b: keys glued to a prefix (planted fakes); the prefix is kept.
        {"glued req-ghp_", "req-" + gh('p'), "req-[secret]"},
        {"glued token_gho_", "token_" + gh('o'), "token_[secret]"},
        {"glued letter ghu_", "abc" + gh('u'), "abc[secret]"},
        {"glued digit ghs_", "9" + gh('s'), "9[secret]"},
        {"glued x-ghr_", "x-" + gh('r'), "x-[secret]"},
        {"glued token_AKIA", "token_" + kAkia, "token_[secret]"},
        {"glued letter AKIA", "id" + kAkia, "id[secret]"},
        {"glued digit AKIA", "7" + kAkia, "7[secret]"},
        {"glued id-xoxb-", "id-" + slack('b'), "id-[secret]"},
        {"glued letter xoxa-", "slack" + slack('a'), "slack[secret]"},
        {"glued a_xoxp-", "a_" + slack('p'), "a_[secret]"},
        {"glued digit xoxr-", "1" + slack('r'), "1[secret]"},
        {"glued a-xoxs-", "a-" + slack('s'), "a-[secret]"},
        {"glued x_sk-", "x_" + kSk, "x_[secret]"},
        {"glued req-sk-", "req-" + kSk, "req-[secret]"},
        {"glued mid-sentence", "see req-" + gh('p') + " now", "see req-[secret] now"},
        {"glued at text start", gh('p') + "-tail", "[secret]-tail"},
        {"glued at text end", "x req-" + gh('p'), "x req-[secret]"},
        {"glued in JSON string", "{\"u\":\"req-" + gh('p') + "\"}", "{\"u\":\"req-[secret]\"}"},
        {"glued in URL query", "?token=a-" + gh('p') + "&x=1", "?token=a-[secret]&x=1"},
        {"glued after placeholder", "[secret]req-" + gh('p'), "[secret]req-[secret]"},
        // MG-1031b: kept words (no key): generic sk- after a letter, bodies one short of the minimum.
        {"kept task-and-proposal", "task-and-proposal-command-name", "task-and-proposal-command-name"},
        {"kept risk-full-and-access", "risk-full-and-access-fail-xx", "risk-full-and-access-fail-xx"},
        {"kept ghp_ 19", "req-" + std::string("gh") + "p_" + kGhBody.substr(0, 19), "req-" + std::string("gh") + "p_" + kGhBody.substr(0, 19)},
        {"kept AKIA 15", "id" + kAkia.substr(0, 19), "id" + kAkia.substr(0, 19)},
        {"kept x_sk- 19", "x_" + kSk.substr(0, 22), "x_" + kSk.substr(0, 22)},
        {"bearer alone", "bearer", "bearer"},
        {"Bearerx", "Bearerx abcdefghij", "Bearerx abcdefghij"},
        {"bearer token", "Authorization: Bearer abcDEF123.xyz", "Authorization: [secret]"},
        {"api key form", "api" + std::string("_key=abc123"), "[secret]"},
        {"x-api-key form", "x-api-key: abc", "[secret]"},
        {"third-party sk-", "use " + std::string("sk-") + "FAKEfake0123456789ab now", "use [secret] now"},
        {"homework", "/homework", "[path]work"},
        {"e-mail with trailing part", "a@b.com.x1", "[email].x1"},
        {"e-mail", "mail a.b@example.com now", "mail [email] now"},
        {"drive", "C:\\Users\\x\\a.mid", "[path]"},
        {"unc", "\\\\server\\share\\a", "[path]"},
        {"file url", "file:///tmp/a", "[path]"},
        {"home", "see /ho" "me/u/x", "see [path]"},
        {"absolute unix", "(/usr/local/bin) x", "([path] x"},
        {"music notation", "C/G V/V 4/4", "C/G V/V 4/4"},
        {"json placeholder value", R"({"password": "[secret]"})", R"({"password": "[secret]"})"},
        {"json value", R"({"password": "pwFAKE"})", R"({"password": "[secret]"})"},
        {"crlf", "a@b.com\r\n" + kAntKey + "\r\n", "[email]\r\n[secret]\r\n"},
        {"tab", "x\t" + kAntKey + "\ty", "x\t[secret]\ty"},
        {"nul", std::string("x\0", 2) + kAntKey + std::string("\0y", 2), std::string("x\0", 2) + "[secret]" + std::string("\0y", 2)},
        {"long run", std::string(300, 'x') + " mail someone@example.com", "[long token] mail [email]"},
    };
    for (const auto& r : rows) expect(r.name, redact(r.in), r.out);

    // Counts: a [secret] JSON value counts nothing; a listed secret over a key token is replaced once with one count.
    {
        RedactionReport r;
        expect("placeholder value text", redact(R"({"password": "[secret]"})", &r), R"({"password": "[secret]"})");
        expectTrue("placeholder value counts nothing", r.total() == 0);
    }
    {
        PrivacyPolicy p;
        p.secrets = {kAntKey};
        RedactionReport r;
        expect("listed over key", mg::ai::redactText("x " + kAntKey + " y", p, &r), "x [secret] y");
        expectTrue("listed over key counts once", r.secrets == 1);
    }
    {
        RedactionReport r;
        redact("a@b.com C:\\x " + kAntKey + " " + std::string(300, 'z'), &r);
        expectTrue("family counts", r.emails == 1 && r.paths == 1 && r.secrets == 2);
    }
    // Size limit: exactly kMaxRedactBytes is redacted, one more byte is withheld with one secret.
    {
        std::string text;
        const std::string tail = " a.b@example.com";
        while (text.size() + 2 + tail.size() <= ss::kMaxRedactBytes) text += "a ";
        text += tail;
        text.append(ss::kMaxRedactBytes - text.size(), ' ');
        expectTrue("exact limit size", text.size() == ss::kMaxRedactBytes);
        RedactionReport r;
        const std::string out = redact(text, &r);
        expectTrue("exact limit redacted", out != kWithheld && out.find("example.com") == std::string::npos && r.emails == 1);
        RedactionReport r2;
        expect("over limit withheld", redact(text + "x", &r2), kWithheld);
        expectTrue("over limit counts one secret", r2.secrets == 1 && r2.emails == 0);
    }
    // Four threads at once while session secrets are registered: outputs equal the single-thread outputs.
    {
        std::vector<std::string> inputs;
        for (const auto& r : rows) inputs.push_back(r.in);
        std::vector<std::string> single;
        for (const auto& in : inputs) single.push_back(redact(in));
        std::vector<int> ok(4, 1);
        std::vector<std::thread> threads;
        for (int t = 0; t < 4; ++t)
            threads.emplace_back([&, t] {
                for (int round = 0; round < 20; ++round)
                    for (std::size_t i = 0; i < inputs.size(); ++i)
                        if (redact(inputs[i]) != single[i]) ok[t] = 0;
            });
        for (int k = 0; k < 200; ++k) mg::ai::registerSessionSecret("SessionFAKE-" + std::to_string(100000 + k));
        for (auto& t : threads) t.join();
        mg::ai::clearSessionSecrets();
        for (int t = 0; t < 4; ++t) expectTrue("thread output equals single-thread output", ok[t] == 1);
    }
    // MG-1031b: one secret counted per glued key.
    {
        RedactionReport r3;
        redact("req-" + gh('p') + " id-" + slack('b') + " x_" + kSk, &r3);
        expectTrue("three glued keys count three secrets", r3.secrets == 3);
    }
    return 0;
}

int unicode() {
    const std::string tok = "abcDEF123.xyz";
    const std::vector<Row> rows = {
        {"U+200B in key", kAnt + "FAKE" + kZw + "fake0123", "[secret]"},
        {"U+200C in key", kAnt + "FAKE" + "\xE2\x80\x8C" + "fake0123", "[secret]"},
        {"U+200D in key", kAnt + "FAKE" + "\xE2\x80\x8D" + "fake0123", "[secret]"},
        {"U+2060 in key", kAnt + "FAKE" + "\xE2\x81\xA0" + "fake0123", "[secret]"},
        {"U+FEFF in key", kAnt + "FAKE" + "\xEF\xBB\xBF" + "fake0123", "[secret]"},
        {"U+00AD in key", kAnt + "FAKE" + "\xC2\xAD" + "fake0123", "[secret]"},
        {"invalid UTF-8 in key", kAnt + "FAKE" + "\xFF" + "fake0123", "[secret]"},
        {"invisible after key stays", kAntKey + kZw + " x", "[secret]" + kZw + " x"},
        {"key tail after U+200B", kAntKey + kZw + "tailFAKE x", "[secret] x"},
        {"api key value tail after U+2060", "api" + std::string("_key=abcFAKE\xE2\x81\xA0") + "tail", "[secret]"},
        {"Bearer U+00A0", "Bearer" + kNbsp + tok, "[secret]"},
        {"Bearer U+2002", "Bearer\xE2\x80\x82" + tok, "[secret]"},
        {"Bearer U+2009", "Bearer\xE2\x80\x89" + tok, "[secret]"},
        {"Bearer U+202F", "Bearer\xE2\x80\xAF" + tok, "[secret]"},
        {"Bearer U+3000", "Bearer\xE3\x80\x80" + tok, "[secret]"},
        {"bearer token through U+200B", "Bearer abcdefgh" + kZw + "FAKEtail", "[secret]"},
        {"api key U+FF1A", "api" + std::string("_key\xEF\xBC\x9A") + "fullFAKE", "[secret]"},
        {"api key U+FF1D", "api" + std::string("_key\xEF\xBC\x9D") + "fullFAKE", "[secret]"},
        {"api key U+00A0 around =", "api" + std::string("_key") + kNbsp + "=" + kNbsp + "valueFAKE", "[secret]"},
        {"api key double quoted", "api" + std::string("_key=\"quoted FAKE\" next"), "[secret] next"},
        {"api key single quoted", "api" + std::string("_key='quotedFAKE' next"), "[secret] next"},
        {"api key quote unterminated", "api" + std::string("_key=\"open FAKE"), "[secret]"},
        {"escaped JSON name", "{\"api\\u005f" + std::string("key\": \"escFAKE\"}"), "{\"api\\u005f" + std::string("key\": \"[secret]\"}")},
        {"escaped JSON name 2", R"({"pass\u0077ord": "escFAKE"})", R"({"pass\u0077ord": "[secret]"})"},
        {"unterminated JSON value", R"({"password": "open FAKE)", R"({"password": "[secret]")"},
        {"[secret]-prefixed value", R"({"password": "[secret]abc"})", R"({"password": "[secret]"})"},
        {"accented drive path", "C:\\Musik\\Gr\xC3\xBC\xC3\x9F" "e.mid", "[path]"},
        {"accented home path", "/ho" "me/jos\xC3\xA9/m\xC3\xBAsica", "[path]"},
        {"CJK lyric", "\xE5\xA4\x9C\xE3\x81\xAE\xE6\xAD\x8C la la", "\xE5\xA4\x9C\xE3\x81\xAE\xE6\xAD\x8C la la"},
        {"emoji", "\xF0\x9F\x8E\xB5 chorus \xF0\x9F\x8E\xB6", "\xF0\x9F\x8E\xB5 chorus \xF0\x9F\x8E\xB6"},
        {"Unicode punctuation", "\xE2\x80\x9Cquoted\xE2\x80\x9D \xE2\x80\x94 dash \xE2\x80\xA6", "\xE2\x80\x9Cquoted\xE2\x80\x9D \xE2\x80\x94 dash \xE2\x80\xA6"},
        {"Unicode space alone", "a" + kNbsp + "b", "a" + kNbsp + "b"},
    };
    for (const auto& r : rows) expect(r.name, redact(r.in), r.out);
    expectTrue("invisibleAt U+200B", ss::invisibleAt(kZw, 0) == 3);
    expectTrue("invisibleAt ASCII", ss::invisibleAt("a", 0) == 0);
    expectTrue("unicodeSpaceAt U+00A0", ss::unicodeSpaceAt(kNbsp, 0) == 2);
    expectTrue("unicodeSpaceAt U+3000", ss::unicodeSpaceAt("\xE3\x80\x80", 0) == 3);
    expectTrue("unicodeSpaceAt truncated", ss::unicodeSpaceAt("\xE3\x80", 0) == 0);
    return 0;
}

double seconds(std::chrono::steady_clock::time_point a) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count();
}

std::string repeat(const std::string& unit, std::size_t bytes) {
    std::string s;
    s.reserve(bytes + unit.size());
    while (s.size() < bytes) s += unit;
    return s;
}

int adversarial() {
    constexpr std::size_t kMb = std::size_t(1) << 20;
    struct In {
        const char* name;
        std::string text;
    };
    const std::vector<In> inputs = {
        {"sk-ant- repeated", repeat(kAnt + " ", kMb)},
        {"sk-ant- glued", repeat(kAnt, kMb)},
        {"Bearer repeated", repeat("Bearer ", kMb)},
        {"Bearer glued", repeat("Bearer", kMb)},
        {"\"password\": repeated", repeat("\"password\": ", kMb)},
        {"\"password\":\" open", "\"password\": \"" + repeat("a ", kMb)},
        {"@ and . repeated", repeat("@.", kMb)},
        {"a@b. repeated", repeat("a@b. ", kMb)},
        {"a@ repeated", repeat("a@", kMb)},
        {"a@ spaced", repeat("a@ ", kMb)},
        {"/a repeated", repeat("/a", kMb)},
        {" /a/a repeated", repeat(" /a/a", kMb)},
        {"C: repeated", repeat("C:", kMb)},
        {" C: repeated", repeat(" C:", kMb)},
        {"\\\\ repeated", repeat("\\\\", kMb)},
        {"\\\\a repeated", repeat("\\\\a ", kMb)},
        {"api_key= repeated", repeat("api" + std::string("_key= "), kMb)},
        {"invisible run", kAnt + "a" + repeat(kZw, kMb)},
        {"file: repeated", repeat("file:/ ", kMb)},
        // MG-1031b glued prefixes, each failing its minimum (no rescans of the same run).
        {"_sk- repeated", repeat("_sk-", kMb)},
        {"xoxa- repeated", repeat("xo" + std::string("xa-"), kMb)},
        {"aghp_ repeated", repeat("agh" + std::string("p_"), kMb)},
        {"-AKIA repeated", repeat("-AK" + std::string("IA"), kMb)},
        {"a-xoxb- repeated", repeat("a-xo" + std::string("xb-"), kMb)},
        // The same prefixes in 200-byte runs (below the 256-byte long-run rule, so the glued pass scans every start).
        {"_sk- runs", repeat(repeat("_sk-", 50) + " ", kMb)},
        {"xoxa- runs", repeat(repeat("xo" + std::string("xa-"), 40) + " ", kMb)},
        {"aghp_ runs", repeat(repeat("agh" + std::string("p_"), 40) + " ", kMb)},
        {"-AKIA runs", repeat(repeat("-AK" + std::string("IA"), 40) + " ", kMb)},
    };
    double worst = 0;
    for (const auto& in : inputs) {
        const auto t0 = std::chrono::steady_clock::now();
        const std::string out = redact(in.text);
        const double s = seconds(t0);
        worst = std::max(worst, s);
        std::printf("adversarial %-22s %8zu bytes -> %8zu bytes in %.3f s\n", in.name, in.text.size(), out.size(), s);
#ifdef NDEBUG
        expectTrue(in.name, s < 2.0);
#endif
    }
    // Mask profiles have no long-run rule: the same kind of input through maskKeys.
    const std::vector<std::pair<ss::MaskProfile, std::string>> masks = {
        {ss::MaskProfile::Connect, repeat(kAnt, kMb)},
        {ss::MaskProfile::Connect, repeat("bearer ", kMb)},
        {ss::MaskProfile::Credential, repeat(kAnt + "a" + kZw, kMb)},
        {ss::MaskProfile::Credential, repeat("bearer ", kMb)},
        {ss::MaskProfile::Credential, repeat("x-api-key:", kMb)},
        {ss::MaskProfile::Credential, repeat("bearer", kMb)},
    };
    for (const auto& [profile, text] : masks) {
        const auto t0 = std::chrono::steady_clock::now();
        const std::string out = ss::maskKeys(text, profile, {"abcd"});
        const double s = seconds(t0);
        worst = std::max(worst, s);
        std::printf("adversarial mask %s %8zu bytes -> %8zu bytes in %.3f s\n", profile == ss::MaskProfile::Connect ? "connect   " : "credential",
                    text.size(), out.size(), s);
#ifdef NDEBUG
        expectTrue("mask adversarial under 2 s", s < 2.0);
#endif
    }
    std::printf("adversarial worst %.3f s\n", worst);
    return 0;
}

int mask() {
    const auto connect = [](const std::string& text, const std::string& key) { return mg::ai::redactKey(text, key); };
    const auto credential = [](const std::string& text, std::vector<std::string> values) {
        return ss::maskKeys(text, ss::MaskProfile::Credential, values);
    };
    expect("connect key", connect("error: key " + kAntKey + " invalid", kAntKey), "error: key [REDACTED] invalid");
    expect("connect plain key", connect("error: key PLAINFAKEKEY invalid", " PLAINFAKEKEY\n"), "error: key [REDACTED] invalid");
    expect("connect sk-ant- to comma", connect("x " + kAnt + "abc,def", ""), "x [REDACTED],def");
    expect("connect sk-ant- to brace", connect("{" + kAnt + "x}", ""), "{[REDACTED]}");
    expect("connect sk-ant- through U+200B", connect(kAnt + "ab" + kZw + "cd e", ""), "[REDACTED] e");
    expect("connect bearer", connect("Authorization: Bearer abc.def", ""), "Authorization: Bearer [REDACTED]");
    expect("connect bearer marker", connect("Bearer [REDACTED]", ""), "Bearer [REDACTED]");
    expect("connect bearer two spaces", connect("Bearer  abc", ""), "Bearer  abc");
    expect("connect bearer upper", connect("BEARER abc", ""), "BEARER [REDACTED]");
    expect("connect bearer U+00A0", connect("Bearer" + kNbsp + "abc", ""), "Bearer" + kNbsp + "[REDACTED]");
    expect("connect bearer key", connect("Bearer " + kAntKey, ""), "Bearer [REDACTED]");
    expect("credential listed", credential("x abcd y", {"abcd"}), "x [REDACTED] y");
    expect("credential short listed", credential("x abc y", {"abc"}), "x abc y");
    expect("credential trimmed listed", credential("x abcd y", {" abcd "}), "x [REDACTED] y");
    expect("credential sk-ant- 4", credential("k " + kAnt + "abcd", {}), "k [REDACTED]");
    expect("credential sk-ant- 3", credential("k " + kAnt + "abc", {}), "k " + kAnt + "abc");
    expect("credential sk-ant- through U+200B", credential("k " + kAnt + "ab" + kZw + "cd", {}), "k [REDACTED]");
    expect("credential sk-ant- tail after U+200B", credential("k " + kAntKey + kZw + "tail x", {}), "k [REDACTED] x");
    expect("credential bearer", credential("Bearer xyz", {}), "Bearer [REDACTED]");
    expect("credential bearer semicolon", credential("bearer abc;def", {}), "bearer [REDACTED];def");
    expect("credential bearer newline", credential("Bearer\nabc", {}), "Bearer\n[REDACTED]");
    expect("credential bearer U+00A0", credential("Bearer" + kNbsp + "abc", {}), "Bearer" + kNbsp + "[REDACTED]");
    expect("credential x-api-key", credential("x-api-key: abc", {}), "x-api-key: [REDACTED]");
    expect("credential X-Api-Key=", credential("X-Api-Key=abc", {}), "X-Api-Key=[REDACTED]");
    expect("credential x-api-key empty", credential("x-api-key: ,", {}), "x-api-key: ,");
    // Session secrets are masked by both profiles.
    mg::ai::registerSessionSecret("SessionFAKE123");
    expect("connect session secret", connect("x SessionFAKE123 y", ""), "x [REDACTED] y");
    expect("credential session secret", credential("x SessionFAKE123 y", {}), "x [REDACTED] y");
    mg::ai::clearSessionSecrets();
    // Over 8 MiB: the marker alone.
    const std::string big(ss::kMaxRedactBytes + 1, 'a');
    expect("connect over limit", connect(big, ""), "[REDACTED]");
    expect("credential over limit", credential(big, {}), "[REDACTED]");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(secret_scan_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "golden") golden();
    else if (which == "unicode") unicode();
    else if (which == "adversarial") adversarial();
    else if (which == "mask") mask();
    else {
        std::fprintf(stderr, "usage: secret_scan_check golden|unicode|adversarial|mask\n");
        return 2;
    }
    if (failures) {
        std::fprintf(stderr, "secret_scan_check %s: %d failures\n", which.c_str(), failures);
        return 1;
    }
    std::printf("secret_scan_check: OK (%s)\n", which.c_str());
    return 0;
}
