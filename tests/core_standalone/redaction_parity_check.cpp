// MG-1031 core.redaction_parity (Qt-free, every preset): the boundary secret scanner never redacts less than the
// retired regular expressions. Every hand case and every generated text runs through the oracle (the old code, kept
// verbatim in redaction_regex_oracle.h) and the product; outputs and counts must be identical, except for reviewed
// differences listed in tests/fixtures/privacy/mg1031-expected-differences.tsv (hand cases by id, generated texts by
// tag). For every case, a planted value the old code removed must not survive in the new output. All values are fake
// and built by concatenation; no key file is read.
//
// Usage: redaction_parity_check <expected-differences.tsv> <output dir>; writes <output dir>/differences.tsv.
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/secret_scan.h"
#include "redaction_regex_oracle.h"

namespace {

using mg::ai::PrivacyPolicy;
using mg::ai::RedactionReport;

// Fake key pieces (never a real key).
const std::string kAnt = std::string("sk-") + "ant-";
const std::string kSk = std::string("s") + "k-";
const std::string kFake20 = std::string("FAKEfake") + "0123456789ab";
const std::string kZw = "\xE2\x80\x8B";   // U+200B
const std::string kNbsp = "\xC2\xA0";     // U+00A0

struct Case {
    std::string id;
    std::string text;
    std::vector<std::string> planted;
    std::vector<std::string> secrets;  // policy secrets
};

std::vector<Case> handCases() {
    const std::string antKey = kAnt + "FAKEfake0123";
    const std::string tok = std::string("abcDEF") + "123.xyz";
    std::vector<Case> c = {
        // JSON credential fields (MG-660 names).
        {"json-password", R"({"password": "hunter2-FAKE"})", {"hunter2-FAKE"}, {}},
        {"json-apikey-underscore", std::string("{\"api") + "_key\":\"v1FAKE\"}", {"v1FAKE"}, {}},
        {"json-apikey-dash", R"({"api-key": "v2FAKE"})", {"v2FAKE"}, {}},
        {"json-apikey-plain", R"({"apikey": "v3FAKE"})", {"v3FAKE"}, {}},
        {"json-x-api-key", R"({"x-api-key": "v4FAKE"})", {"v4FAKE"}, {}},
        {"json-access-token", R"({"access_token":"at-FAKE"})", {"at-FAKE"}, {}},
        {"json-refresh-token", R"({"refresh_token":"rt-FAKE"})", {"rt-FAKE"}, {}},
        {"json-auth-token", R"({"auth_token":"au-FAKE"})", {"au-FAKE"}, {}},
        {"json-api-token", R"({"api_token":"ap-FAKE"})", {"ap-FAKE"}, {}},
        {"json-id-token", R"({"id_token":"id-FAKE"})", {"id-FAKE"}, {}},
        {"json-bearer-token", R"({"bearer_token":"bt-FAKE"})", {"bt-FAKE"}, {}},
        {"json-session-token", R"({"session_token":"st-FAKE"})", {"st-FAKE"}, {}},
        {"json-passwd", R"({"passwd":"pw-FAKE"})", {"pw-FAKE"}, {}},
        {"json-secret", R"({"secret":"se-FAKE"})", {"se-FAKE"}, {}},
        {"json-client-secret", R"({"client_secret":"cs-FAKE"})", {"cs-FAKE"}, {}},
        {"json-authorization", R"({"authorization":"Basic FAKEdXNlcg=="})", {"FAKEdXNlcg=="}, {}},
        {"json-upper-name", R"({"PASSWORD": "up-FAKE"})", {"up-FAKE"}, {}},
        {"json-spaces", "{\"password\"  :\t  \"x y z FAKE\"}", {"x y z FAKE"}, {}},
        {"json-escaped-value", R"({"password": "a\"b\\c-FAKE"})", {"c-FAKE"}, {}},
        {"json-token-kept", R"({"token": "rev-123"})", {}, {}},
        {"json-placeholder", R"({"password": "[secret]"})", {}, {}},
        {"json-number", R"({"password": 1234})", {}, {}},
        {"json-two-fields", R"({"password":"p1-FAKE","secret":"p2-FAKE","name":"song"})", {"p1-FAKE", "p2-FAKE"}, {}},
        {"json-newline", "{\"password\":\n\"nl-FAKE\"}", {"nl-FAKE"}, {}},
        {"json-empty-value", R"({"password": ""})", {}, {}},
        {"json-nested", R"({"auth":{"access_token":"ne-FAKE"}})", {"ne-FAKE"}, {}},
        {"json-name-only", R"("password" is a word)", {}, {}},
        // Retired-regex leaks (research R9): new rules.
        {"json-placeholder-prefix", R"({"password": "[secret]tail-FAKE"})", {}, {}},
        {"json-placeholder-upper", R"({"password": "[SECRET]"})", {}, {}},
        {"json-escaped-name", std::string("{\"api\\u005f") + "key\": \"esc-FAKE\"}", {}, {}},
        {"json-escaped-name-2", R"({"pass\u0077ord": "esc2-FAKE"})", {}, {}},
        {"json-unterminated", R"({"password": "open-FAKE)", {}, {}},
        {"json-backslash-newline", "{\"password\": \"a\\\nb-FAKE\"}", {}, {}},
        // sk-ant- keys.
        {"skant-basic", "key " + antKey + " end", {antKey}, {}},
        {"skant-short", kAnt + "abc", {}, {}},
        {"skant-exactly-8", kAnt + "abcdefgh", {kAnt + "abcdefgh"}, {}},
        {"skant-7", kAnt + "abcdefg", {}, {}},
        {"skant-parens", "(" + antKey + ")", {antKey}, {}},
        {"skant-quoted", "\"" + antKey + "\"", {antKey}, {}},
        {"skant-after-colons", "x::" + antKey, {antKey}, {}},
        {"skant-after-equals", "k==" + antKey + ";", {antKey}, {}},
        {"skant-double-prefix", kAnt + kAnt + "abcdefgh", {"abcdefgh"}, {}},
        {"skant-task-antenna", "task-antenna sk-antique", {}, {}},
        {"skant-end-of-text", "the key is " + antKey, {antKey}, {}},
        {"skant-start-of-text", antKey + " is the key", {antKey}, {}},
        {"skant-long-300", kAnt + std::string(300, 'k'), {std::string(300, 'k')}, {}},
        {"skant-zw-200b", kAnt + "FAKE" + kZw + "fake0123", {}, {}},
        {"skant-zw-200c", kAnt + "FAKE" + "\xE2\x80\x8C" + "fake0123", {}, {}},
        {"skant-zw-200d", kAnt + "FAKE" + "\xE2\x80\x8D" + "fake0123", {}, {}},
        {"skant-zw-2060", kAnt + "FAKE" + "\xE2\x81\xA0" + "fake0123", {}, {}},
        {"skant-zw-feff", kAnt + "FAKE" + "\xEF\xBB\xBF" + "fake0123", {}, {}},
        {"skant-shy", kAnt + "FAKE" + "\xC2\xAD" + "fake0123", {}, {}},
        {"skant-invalid-utf8", kAnt + "FAKE" + "\xFF" + "fake0123", {}, {}},
        // Third-party key formats.
        {"tp-sk-20", "use " + kSk + kFake20 + " now", {kFake20}, {}},
        {"tp-sk-19", "use " + kSk + kFake20.substr(0, 19) + " now", {}, {}},
        {"tp-sk-start", kSk + kFake20, {kFake20}, {}},
        {"tp-sk-after-letter", "x" + kSk + kFake20, {}, {}},
        {"tp-sk-after-dash", "-" + kSk + kFake20, {}, {}},
        {"tp-ghp", "gh" + std::string("p_") + kFake20, {kFake20}, {}},
        {"tp-gho", "(gh" + std::string("o_") + kFake20 + ")", {kFake20}, {}},
        {"tp-ghu", " gh" + std::string("u_") + kFake20, {kFake20}, {}},
        {"tp-ghs", ",gh" + std::string("s_") + kFake20, {kFake20}, {}},
        {"tp-ghr", ";gh" + std::string("r_") + kFake20, {kFake20}, {}},
        {"tp-ghx", " gh" + std::string("x_") + kFake20, {}, {}},
        {"tp-akia", " AK" + std::string("IA") + "FAKE0123456789AB", {"FAKE0123456789AB"}, {}},
        {"tp-akia-20", " AK" + std::string("IA") + "FAKE0123456789ABCDEF", {"FAKE0123456789AB"}, {}},
        {"tp-akia-lower", " AK" + std::string("IA") + "fake0123456789ab", {}, {}},
        {"tp-xoxb", " xo" + std::string("xb-") + "FAKE012345", {"FAKE012345"}, {}},
        {"tp-xoxp", " xo" + std::string("xp-") + "FAKE012345-x", {"FAKE012345-x"}, {}},
        {"tp-xoxc", " xo" + std::string("xc-") + "FAKE012345", {}, {}},
        {"tp-adjacent", kSk + kFake20 + "," + kSk + kFake20 + "Z", {kFake20}, {}},
        {"tp-dot-adjacent", kSk + kFake20 + "." + kSk + kFake20, {kFake20}, {}},
        {"tp-zw-split", " " + kSk + "FAKEfake01" + kZw + "23456789abcd", {}, {}},
        // Bearer.
        {"bearer-basic", "Authorization: Bearer " + tok, {tok}, {}},
        {"bearer-lower", "bearer " + tok, {tok}, {}},
        {"bearer-upper", "BEARER " + tok, {tok}, {}},
        {"bearer-short", "Bearer abc", {}, {}},
        {"bearer-alone", "Bearer", {}, {}},
        {"bearer-glued", "Bearerx abcdefghijkl", {}, {}},
        {"bearer-tab", "Bearer\t" + tok, {tok}, {}},
        {"bearer-spaces", "Bearer    " + tok, {tok}, {}},
        {"bearer-newline", "Bearer\r\n" + tok, {tok}, {}},
        {"bearer-jwt", "Bearer eyJFAKE.eyJfake.sigFAKE-_=", {"eyJFAKE.eyJfake.sigFAKE"}, {}},
        {"bearer-nbsp", "Bearer" + kNbsp + tok, {}, {}},
        {"bearer-2002", "Bearer\xE2\x80\x82" + tok, {}, {}},
        {"bearer-2009", "Bearer\xE2\x80\x89" + tok, {}, {}},
        {"bearer-202f", "Bearer\xE2\x80\xAF" + tok, {}, {}},
        {"bearer-3000", "Bearer\xE3\x80\x80" + tok, {}, {}},
        {"bearer-zw-token", "Bearer abcdefgh" + kZw + "FAKEtail", {}, {}},
        // api-key forms.
        {"apikey-eq", "api" + std::string("_key=abc123FAKE"), {"abc123FAKE"}, {}},
        {"apikey-colon", "api-key: abcFAKE", {"abcFAKE"}, {}},
        {"apikey-plain", "apikey=abcFAKE2", {"abcFAKE2"}, {}},
        {"apikey-x", "x-api-key: abcFAKE3", {"abcFAKE3"}, {}},
        {"apikey-x-upper", "X-API-KEY:abcFAKE4", {"abcFAKE4"}, {}},
        {"apikey-spaces", "api" + std::string("_key   =   abcFAKE5"), {"abcFAKE5"}, {}},
        {"apikey-comma", "api" + std::string("_key=abcFAKE6,next"), {"abcFAKE6"}, {}},
        {"apikey-empty", "api" + std::string("_key= ;"), {}, {}},
        {"apikey-url", "https://h.example/x?api" + std::string("_key=abcFAKE7&x=1"), {"abcFAKE7"}, {}},
        {"apikey-no-sep", "api" + std::string("_key abcFAKE8"), {}, {}},
        {"apikey-quoted-double", "api" + std::string("_key=\"quoted FAKE\""), {}, {}},
        {"apikey-quoted-single", "api" + std::string("_key='quotedFAKE2'"), {}, {}},
        {"apikey-quoted-open", "api" + std::string("_key=\"openFAKE"), {}, {}},
        {"apikey-ff1a", "api" + std::string("_key\xEF\xBC\x9A") + "fullFAKE", {}, {}},
        {"apikey-ff1d", "api" + std::string("_key\xEF\xBC\x9D") + "fullFAKE2", {}, {}},
        {"apikey-nbsp", "api" + std::string("_key") + kNbsp + "=nbspFAKE", {}, {}},
        // E-mail addresses.
        {"email-basic", "mail a.b@example.com now", {"a.b@example.com"}, {}},
        {"email-plus", "x+tag@mail.example.org", {"x+tag@mail.example.org"}, {}},
        {"email-trailing", "a@b.com.x1", {}, {}},
        {"email-at-at", "a@b@c.com", {"b@c.com"}, {}},
        {"email-no-tld", "a@b", {}, {}},
        {"email-one-letter", "a@b.c", {}, {}},
        {"email-double-dot", "a@b..com", {}, {}},
        {"email-angle", "<a@b.com>", {"a@b.com"}, {}},
        {"email-leading-dot", ".a@b.com", {}, {}},
        {"email-percent", "a%b@c-d.e.fr", {"a%b@c-d.e.fr"}, {}},
        {"email-two", "a@b.com,c@d.org", {"a@b.com", "c@d.org"}, {}},
        {"email-long-run", std::string(300, 'x') + " mail someone@example.com", {"someone@example.com"}, {}},
        // Paths.
        {"file-url-3", "open file:///C:/x/y.mid now", {"C:/x/y.mid"}, {}},
        {"file-url-2", "FILE://host/share/x", {"host/share/x"}, {}},
        {"file-url-1", "file:/x", {}, {}},
        {"unc", "\\\\server\\share\\f.txt", {"server"}, {}},
        {"unc-no-share", "\\\\server", {}, {}},
        {"unc-triple", "\\\\\\server\\share", {}, {}},
        {"drive-back", "C:\\Users\\name\\song.mid", {"name"}, {}},
        {"drive-forward", "see D:/data/x", {"D:/data"}, {}},
        {"drive-after-letter", "xC:\\a", {}, {}},
        {"drive-after-dash", "-C:\\a\\b", {}, {}},
        {"drive-colon-only", "C: major", {}, {}},
        {"drive-quoted", "\"E:\\music\\a b\"", {}, {}},
        {"home", "/ho" "me/user/x", {"user"}, {}},
        {"homework", "/homework", {}, {}},
        {"home-users", "(/Users/name/Music)", {"name"}, {}},
        {"home-tmp", " /tmp", {}, {}},
        {"home-tilde", "~/music/a.mid", {"a.mid"}, {}},
        {"home-after-eq", "path=/ho" "me/x", {}, {}},
        {"home-after-letter", "a/ho" "me/x", {}, {}},
        {"abs-unix", "run /usr/local/bin/x", {"/usr/local"}, {}},
        {"abs-single", "/usr", {}, {}},
        {"music-slashes", "C/G V/V 4/4 Am7/G", {}, {}},
        {"abs-parens", "(/a/b)", {}, {}},
        // Mixed, placeholders, separators.
        {"mixed", "user a@b.com key " + antKey + " at C:\\x and Bearer " + tok, {"a@b.com", antKey, tok}, {}},
        {"placeholders", "[secret] [email] [path] [long token] \"[secret]\"", {}, {}},
        {"crlf", "a@b.com\r\n" + antKey + "\r\n", {"a@b.com", antKey}, {}},
        {"nul", std::string("x\0", 2) + antKey + std::string("\0y", 2), {antKey}, {}},
        // MG-5320: escapes of JSON text at the edges of a private value.
        {"esc-home", "x\\n/ho" "me/quint/a", {"quint"}, {}},
        {"esc-home-slash", "x\\/ho" "me/quint/a", {"quint"}, {}},
        {"esc-sk", "x\\n" + kSk + kFake20, {kFake20}, {}},
        {"esc-drive", "x\\nC:\\\\Users\\\\quint", {"quint"}, {}},
        {"esc-path-quote", "see \\\"C:\\\\quint\\\\a\\\" end", {"quint"}, {}},
        {"esc-email", "x\\nquint@example.com", {"quint"}, {}},
        {"esc-bearer", "Bearer\\nabcDEF123xyz", {"abcDEF123xyz"}, {}},
        {"esc-password", "{\\\"password\\\": \\\"pwFAKE9\\\"}", {"pwFAKE9"}, {}},
        {"esc-api-quoted", std::string("api") + "_key=\\\"qFAKE77\\\"", {"qFAKE77"}, {}},
        {"esc-unc-quote", "\\\\nas01\\\" end", {"nas01"}, {}},
        {"esc-nothing", "one\\ntwo\\t\\\"three\\\" C/G", {}, {}},
        {"empty", "", {}, {}},
        {"listed", "my MyFakeSecret here", {"MyFakeSecret"}, {"MyFakeSecret"}},
        {"listed-overlap", "x " + antKey + " y", {antKey}, {"FAKEfake"}},
        {"listed-short", "abc abc", {}, {"abc"}},
    };
    return c;
}

// Generated corpus: fragments with planted values; tags mark the new-rule forms.
struct Fragment {
    std::string text;
    std::string planted;
    std::string tag;  // empty: old and new must agree exactly
};

std::vector<Fragment> fragments() {
    const std::string antKey = kAnt + "FAKEfake0123";
    return {
        {"hello", "", ""}, {"world", "", ""}, {"C/G", "", ""}, {"V/V", "", ""}, {"4/4", "", ""}, {"Am7", "", ""},
        {"bar 12", "", ""}, {"chorus", "", ""}, {"x=1", "", ""}, {"a:b", "", ""}, {"(verse)", "", ""},
        {"[intro]", "", ""}, {"{x}", "", ""}, {"\"quoted words\"", "", ""}, {"'single'", "", ""}, {"[secret]", "", ""},
        {antKey, antKey, ""}, {kSk + kFake20, kFake20, ""}, {"gh" + std::string("p_") + kFake20, kFake20, ""},
        {"AK" + std::string("IA") + "FAKE0123456789AB", "FAKE0123456789AB", ""}, {"xo" + std::string("xb-") + "FAKE012345", "FAKE012345", ""},
        {"Bearer abcDEF123.xyz", "abcDEF123.xyz", ""}, {"Authorization: Bearer tokFAKE12345", "tokFAKE12345", ""},
        {"api" + std::string("_key=valFAKE1"), "valFAKE1", ""}, {"x-api-key: valFAKE2", "valFAKE2", ""}, {"apikey:valFAKE3", "valFAKE3", ""},
        {R"("password": "pwFAKE1")", "pwFAKE1", ""}, {"{\"api" + std::string("_key\":\"jkFAKE2\"}"), "jkFAKE2", ""},
        {R"("token": "rev-9")", "", ""}, {R"("secret":"seFAKE3")", "seFAKE3", ""},
        {"a.b@example.com", "a.b@example.com", ""}, {"x+y@mail.example.org", "x+y@mail.example.org", ""}, {"a@b.com.x1", "", ""},
        {"/ho" "me/u/x", "", ""}, {"C:\\Users\\u", "", ""}, {"\\\\srv\\share\\f", "", ""}, {"file:///tmp/x", "", ""},
        {"~/music", "", ""}, {"/usr/lib/x", "", ""}, {"/homework", "", ""}, {"D:/data", "", ""},
        {kAnt + "ab" + kZw + "cdefghij", "", "unicode"}, {"Bearer" + kNbsp + "tokFAKE999", "", "unicode"},
        {"api" + std::string("_key\xEF\xBC\x9A") + "fwFAKE", "", "unicode"}, {"api" + std::string("_key=\"q FAKE\""), "", "quoted_api_key"},
        {"api" + std::string("_key='qFAKE'"), "", "quoted_api_key"}, {"{\"api\\u005f" + std::string("key\": \"eFAKE\"}"), "", "escaped_name"},
        {R"("password": "[secret]pFAKE")", "", "placeholder_prefix"},
    };
}

std::string escape(const std::string& s) {
    std::string o;
    for (const char c : s) {
        if (c == '\t') o += "\\t";
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c == '\\') o += "\\\\";
        else if (c == '\0') o += "\\0";
        else o += c;
    }
    return o;
}

// MG-1031b: true when the text holds a third-party key glued to a key-character prefix (the forms the second-stage
// glued pass redacts and the retired regex missed): GitHub, AWS or Slack after [A-Za-z0-9_-], generic sk- after - or _.
bool hasGluedKey(const std::string& t) {
    auto key = [](unsigned char c) { return std::isalnum(c) || c == '_' || c == '-'; };
    auto runOf = [&](std::size_t i, auto cls) {
        std::size_t n = 0;
        while (i + n < t.size() && cls(static_cast<unsigned char>(t[i + n]))) ++n;
        return n;
    };
    auto alnum = [](unsigned char c) { return std::isalnum(c) != 0; };
    auto slack = [](unsigned char c) { return std::isalnum(c) || c == '-'; };
    auto akia = [](unsigned char c) { return std::isdigit(c) || (c >= 'A' && c <= 'Z'); };
    for (std::size_t p = 1; p < t.size(); ++p) {
        const unsigned char prev = static_cast<unsigned char>(t[p - 1]);
        if (!key(prev)) continue;
        const std::string_view r(t.data() + p, t.size() - p);
        if (r.size() > 4 && r.substr(0, 2) == "gh" && std::string_view("pousr").find(r[2]) != std::string_view::npos && r[3] == '_' &&
            runOf(p + 4, alnum) >= 20)
            return true;
        if (r.substr(0, 4) == "AKIA" && runOf(p + 4, akia) >= 16) return true;
        if (r.size() > 5 && r.substr(0, 3) == "xox" && std::string_view("abprs").find(r[3]) != std::string_view::npos && r[4] == '-' &&
            runOf(p + 5, slack) >= 10)
            return true;
        if ((prev == '-' || prev == '_') && r.substr(0, 3) == "sk-" && runOf(p + 3, key) >= 20) return true;
    }
    return false;
}

// MG-5320: true when the text holds a place where a backslash changes the result: before the letter of an escape, '/', '~' or a quote
// mark, or doubled after a drive's colon.
bool hasEscapePlace(const std::string& t) {
    for (std::size_t p = 0; p + 1 < t.size(); ++p)
        if (t[p] == '\\' && std::string_view("ntrbfu/~\"\\").find(t[p + 1]) != std::string_view::npos) return true;
    return false;
}

std::size_t longestRun(const std::string& t) {
    std::size_t best = 0, run = 0;
    for (const char ch : t) {
        const unsigned char c = static_cast<unsigned char>(ch);
        const bool sep = c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r' || c == '"' || c == '\'' || c == '<' ||
                         c == '>' || c == '|' || c == ',' || c == ';';
        run = sep ? 0 : run + 1;
        best = std::max(best, run);
    }
    return best;
}

// The words of a text (split at the run separators), at least 4 bytes long.
std::vector<std::string> words(const std::string& t) {
    std::vector<std::string> out;
    std::string w;
    auto flush = [&] {
        if (w.size() >= 4) out.push_back(w);
        w.clear();
    };
    for (const char ch : t) {
        const unsigned char c = static_cast<unsigned char>(ch);
        const bool sep = c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r' || c == '"' || c == '\'' || c == '<' ||
                         c == '>' || c == '|' || c == ',' || c == ';';
        if (sep) flush();
        else w += ch;
    }
    flush();
    return out;
}

bool sameCounts(const RedactionReport& a, const RedactionReport& b) {
    return a.secrets == b.secrets && a.emails == b.emails && a.paths == b.paths && a.personal == b.personal;
}

}  // namespace

MG_TEST_MAIN_ARGS(redaction_parity_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: redaction_parity_check <expected-differences.tsv> <output dir>\n");
        return 2;
    }
    mg::ai::clearSessionSecrets();
    std::set<std::string> expected;
    {
        std::ifstream in(argv[1]);
        if (!in) {
            std::fprintf(stderr, "cannot read %s\n", argv[1]);
            return 2;
        }
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            expected.insert(line.substr(0, line.find('\t')));
        }
    }
    std::filesystem::create_directories(argv[2]);
    std::ofstream diff(std::filesystem::path(argv[2]) / "differences.tsv", std::ios::binary);
    diff << "id\treason\told\tnew\n";
    int failures = 0, cases = 0, identical = 0, reviewed = 0;
    auto fail = [&](const std::string& id, const std::string& what) {
        ++failures;
        std::fprintf(stderr, "FAIL %s: %s\n", id.c_str(), what.c_str());
    };
    std::string currentText;
    auto planted = [&](const std::string& id, const std::vector<std::string>& values, const std::string& old, const std::string& now) {
        for (const auto& v : values)
            if (!v.empty() && old.find(v) == std::string::npos && now.find(v) != std::string::npos)
                fail(id, "weaker: '" + escape(v) + "' survives; text '" + escape(currentText) + "' old '" + escape(old) + "' new '" + escape(now) + "'");
        // FR-004: every input word the old redaction removed is removed by the new one too.
        for (const auto& w : words(currentText))
            if (old.find(w) == std::string::npos && now.find(w) != std::string::npos)
                fail(id, "weaker: word '" + escape(w) + "' survives; text '" + escape(currentText) + "' old '" + escape(old) + "' new '" + escape(now) + "'");
    };

    // 1. Hand cases.
    for (const auto& c : handCases()) {
        ++cases;
        PrivacyPolicy p;
        p.secrets = c.secrets;
        RedactionReport ro, rn;
        currentText = c.text;
        const std::string old = oracle::redactText(c.text, p, &ro);
        const std::string now = mg::ai::redactText(c.text, p, &rn);
        planted(c.id, c.planted, old, now);
        const bool listed = expected.count(c.id) > 0;
        if (old == now && sameCounts(ro, rn)) {
            ++identical;
            continue;
        }
        if (!listed) {
            fail(c.id, "unreviewed difference: old '" + escape(old) + "' new '" + escape(now) + "'");
            continue;
        }
        ++reviewed;
        diff << c.id << "\treviewed\t" << escape(old) << '\t' << escape(now) << '\n';
    }

    // 2. Mask profiles (redactKey and redactSecrets).
    struct MaskCase {
        std::string id;
        bool connect;
        std::string text;
        std::vector<std::string> values;
    };
    const std::string antKey = kAnt + "FAKEfake0123";
    const std::vector<MaskCase> masks = {
        {"mask-connect-key", true, "error: key " + antKey + " invalid", {antKey}},
        {"mask-connect-key-only", true, "error: key PLAINFAKEKEY invalid", {"PLAINFAKEKEY"}},
        {"mask-connect-trimmed-key", true, "k PLAINFAKEKEY", {"  PLAINFAKEKEY \n"}},
        {"mask-connect-empty-key", true, "nothing here", {""}},
        {"mask-connect-skant", true, "x " + kAnt + "abc,def", {""}},
        {"mask-connect-skant-brace", true, "{" + kAnt + "x}", {""}},
        {"mask-connect-skant-bare", true, kAnt, {""}},
        {"mask-connect-bearer", true, "Authorization: Bearer abc.def", {""}},
        {"mask-connect-bearer-marker", true, "Bearer [REDACTED]", {""}},
        {"mask-connect-bearer-two-spaces", true, "Bearer  abc", {""}},
        {"mask-connect-bearer-tab", true, "Bearer\tabc", {""}},
        {"mask-connect-bearer-upper", true, "BEARER abc", {""}},
        {"mask-connect-bearer-twice", true, "bearer bearer x", {""}},
        {"mask-connect-bearer-key", true, "Bearer " + antKey, {""}},
        {"mask-connect-skant-zw", true, kAnt + "ab" + kZw + "cd", {""}},
        {"mask-connect-bearer-nbsp", true, "Bearer" + kNbsp + "abc", {""}},
        {"mask-cred-listed", false, "x abcd y", {"abcd"}},
        {"mask-cred-short", false, "x abc y", {"abc"}},
        {"mask-cred-trimmed", false, "x abcd y", {" abcd "}},
        {"mask-cred-skant-4", false, "k " + kAnt + "abcd", {}},
        {"mask-cred-skant-3", false, "k " + kAnt + "abc", {}},
        {"mask-cred-bearer", false, "Bearer xyz", {}},
        {"mask-cred-bearer-semicolon", false, "bearer abc;def", {}},
        {"mask-cred-bearer-newline", false, "Bearer\nabc", {}},
        {"mask-cred-xapikey", false, "x-api-key: abc", {}},
        {"mask-cred-xapikey-eq", false, "X-Api-Key=abc", {}},
        {"mask-cred-xapikey-spaces", false, "x-api-key  :  abc def", {}},
        {"mask-cred-xapikey-empty", false, "x-api-key: ,", {}},
        {"mask-cred-mixed", false, "Bearer " + antKey + " x-api-key: " + antKey, {}},
        {"mask-cred-skant-zw", false, "k " + kAnt + "ab" + kZw + "cd", {}},
        {"mask-cred-bearer-nbsp", false, "Bearer" + kNbsp + "abc", {}},
    };
    for (const auto& m : masks) {
        ++cases;
        const std::string old = m.connect ? oracle::maskConnect(m.text, m.values.empty() ? std::string() : m.values.front())
                                          : oracle::maskCredential(m.text, m.values);
        const std::string now = mg::ai::secretscan::maskKeys(
            m.text, m.connect ? mg::ai::secretscan::MaskProfile::Connect : mg::ai::secretscan::MaskProfile::Credential, m.values);
        currentText = m.text;
        planted(m.id, {}, old, now);
        if (old == now) {
            ++identical;
            continue;
        }
        if (now.find("[REDACTED]") == std::string::npos && old.find("[REDACTED]") != std::string::npos) fail(m.id, "weaker mask");
        if (!expected.count(m.id)) {
            fail(m.id, "unreviewed difference: old '" + escape(old) + "' new '" + escape(now) + "'");
            continue;
        }
        ++reviewed;
        diff << m.id << "\treviewed\t" << escape(old) << '\t' << escape(now) << '\n';
    }

    // 3. Generated corpus: fixed seed, 3,000 texts of 1..20 fragments (<= 4 KiB).
    const auto frags = fragments();
    static const char* kSeparators[] = {" ", ", ", "\n", "; ", "(", ")", "=", ":", "\t", "", "/", "\\", "|", "<", ">", "{", "}",
                                        "[", "]", "\r\n", "  ", ".", "-", "@"};
    std::mt19937 rng(1031u);
    std::map<std::string, int> taggedDiffs;
    int generated = 0, generatedIdentical = 0;
    for (int n = 0; n < 3000; ++n) {
        const int count = 1 + static_cast<int>(rng() % 20u);
        std::string text;
        std::vector<std::string> plantedValues;
        std::set<std::string> tags;
        const bool allowNewRule = rng() % 5u == 0;  // one text in five may hold new-rule fragments
        for (int k = 0; k < count; ++k) {
            const char* separator = k ? kSeparators[rng() % (sizeof kSeparators / sizeof *kSeparators)] : "";
            const Fragment* pick = &frags[rng() % frags.size()];
            while (!allowNewRule && !pick->tag.empty()) pick = &frags[rng() % frags.size()];
            const auto& f = *pick;
            if (text.size() + 2 + f.text.size() > 4096) break;  // whole fragments only (a cut one would open a quote)
            text += separator;
            text += f.text;
            if (!f.planted.empty()) plantedValues.push_back(f.planted);
            if (!f.tag.empty()) tags.insert(f.tag);
        }
        if (longestRun(text) > mg::ai::secretscan::kMaxRun) tags.insert("long_run");
        if (hasGluedKey(text)) tags.insert("glued_key");  // MG-1031b
        if (hasEscapePlace(text)) tags.insert("json_escape");  // MG-5320
        ++generated;
        ++cases;
        const std::string id = "gen-" + std::to_string(n);
        RedactionReport ro, rn;
        currentText = text;
        const std::string old = oracle::redactText(text, PrivacyPolicy{}, &ro);
        const std::string now = mg::ai::redactText(text, PrivacyPolicy{}, &rn);
        planted(id, plantedValues, old, now);
        if (old == now && sameCounts(ro, rn)) {
            ++identical;
            ++generatedIdentical;
            continue;
        }
        if (tags.empty()) {
            fail(id, "unreviewed difference: text '" + escape(text) + "' old '" + escape(old) + "' new '" + escape(now) + "'");
            continue;
        }
        std::string tagText;
        for (const auto& t : tags) tagText += (tagText.empty() ? "" : "+") + t;
        bool allListed = true;
        for (const auto& t : tags) allListed = allListed && expected.count("generated:" + t) > 0;
        if (!allListed) {
            fail(id, "difference with unlisted tag " + tagText);
            continue;
        }
        ++reviewed;
        ++taggedDiffs[tagText];
        diff << id << "\tgenerated:" << tagText << '\t' << escape(old) << '\t' << escape(now) << '\n';
    }
    for (const auto& [tag, k] : taggedDiffs) std::printf("generated differences %s: %d\n", tag.c_str(), k);
    std::printf("redaction_parity_check: cases %d, identical %d, reviewed differences %d, generated %d (identical %d), failures %d\n",
                cases, identical, reviewed, generated, generatedIdentical, failures);
    if (failures) return 1;
    std::puts("redaction_parity_check: OK");
    return 0;
}
