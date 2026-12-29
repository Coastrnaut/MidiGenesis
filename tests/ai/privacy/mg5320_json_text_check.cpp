// MG-5320 Qt-free check core.mg5320_json_text: private values are found inside JSON text too, where a line break is written \n and a
// quote mark \", in JSON inside JSON, and at the edges of an escape; the JSON can be read afterwards. The table is the measurement of
// 2026-12-29 (mg-5320-today.txt and mg-5320-today2.txt) as a test. All names and keys are made up; no network, no Qt.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }

const std::vector<TrackAlias> kTracks = {{"Velvet Lead", "lead 1"}, {"Nova", "pad 1"}, {"trumpet solo", "brass 1"}};

PrivacyPolicy policyFor(const std::string& person) {
    PrivacyPolicy p;
    p.personalTerms = {person};
    p.secrets = {"listed-planted-secret"};
    return p;
}

// The text as the one masking step gives it to a provider.
std::string masked(const std::string& text, const std::string& person = "Greta") {
    StructuredRequest r;
    r.model = "mock-model";
    r.songTracks = kTracks;
    r.turns = {{"user", text, {}, {}}};
    return sanitizeRequest(r, policyFor(person)).turns.front().text;
}

// `text` as the value of a JSON object, `depth` times, and back again.
std::string wrapped(std::string text, int depth) {
    for (int d = 0; d < depth; ++d) {
        Json o = Json::object();
        o["lyric"] = text;
        text = o.dump();
    }
    return text;
}
bool unwrapped(std::string text, int depth, std::string* inner) {
    for (int d = 0; d < depth; ++d) {
        const auto j = Json::parse(text);
        if (!j.ok()) return false;
        text = j.value()["lyric"].asString();
    }
    *inner = text;
    return true;
}

struct Kind {
    const char* what;
    std::string value;
    const char* probe;    // a part of the value that no other rule would take away
    bool takesNextWord;   // SC-001, FR-003: the word after it goes with it when an escape follows directly
};

std::vector<Kind> kinds() {
    const std::string sk = std::string("s") + "k-", api = std::string("api") + "_key", q(40, 'q');
    std::vector<Kind> out = {
        {"personal word", "Greta", "Greta", false},
        {"track name", "Velvet Lead", "Velvet", false},
        {"e-mail", "quint@example.com", "quint", false},
        {"Windows path", "C:\\Users\\quint\\song.mid", "quint", true},
        {"network path", "\\\\server\\quint\\x", "quint", true},
        {"file address", "file:///C:/quint/x.mid", "quint", true},
        {"/home path", "/ho" "me/quint/x", "quint", true},
        {"/data path", "/data/quint/x", "quint", true},
        {"~/ path", "~/quint/x", "quint", true},
        {"listed secret", "listed-planted-secret", "planted", false},
        {"Claude key", sk + "ant-" + q, "qqqq", false},
        {"general key", sk + q, "qqqq", false},
        {"GitHub key", "gh" + std::string("p_") + q, "qqqq", false},
        {"AWS key", "AK" + std::string("IA") + std::string(16, 'Q'), "QQQQ", false},
        {"Bearer", "Bearer " + q, "qqqq", false},
        {"api key", api + "=" + q, "qqqq", true},
        {"quoted api key", api + "=\"" + q + "\"", "qqqq", false},
        {"password field", "{\"password\": \"quiet-quint\"}", "quint", false},
        {"long run", std::string(300, 'q'), "qqqq", true},
        {"key in quotes", "\"" + sk + q + "\"", "qqqq", false},
    };
    // FR-002: a break inside a form that allows blanks.
    for (const std::string b : {"\n", "\t", "\r"}) {
        out.push_back({"Bearer with a break", "Bearer" + b + q, "qqqq", false});
        out.push_back({"api key, break before the sign", api + b + "= " + q, "qqqq", true});
        out.push_back({"api key, break and blank after the sign", api + "=" + b + " " + q, "qqqq", true});
        out.push_back({"quoted api key with a break", api + "=" + b + "\"" + q + "\"", "qqqq", false});
        out.push_back({"password, break before the colon", "{\"password\"" + b + ": \"quiet-quint\"}", "quint", false});
        out.push_back({"password, break after the colon", "{\"password\":" + b + "\"quiet-quint\"}", "quint", false});
    }
    return out;
}

struct Around {
    const char* what;
    std::string before, after;
    bool escapeAfter;
};
const std::vector<Around> kAround = {
    {"blank", "x ", " y", false},         {"\\n before", "x\n", " y", false},   {"\\n after", "x ", "\ny", true},
    {"\\t before", "x\t", " y", false},   {"\\t after", "x ", "\ty", true},     {"\\r before", "x\r", " y", false},
    {"\\r after", "x ", "\ry", true},     {"\\b before", "x\b", " y", false},   {"\\f before", "x\f", " y", false},
    {"\\u before", "x\x01", " y", false}, {"\\u after", "x ", "\x01y", true},   {"quote before", "x\"", " y", false},
    {"quote after", "x ", "\" y", false}, {"backslash before", "x\\", " y", false}, {"backslash after", "x ", "\\ y", false},
};

// SC-001, SC-002, SC-007
void table() {
    int cases = 0;
    for (const auto& k : kinds())
        for (const auto& a : kAround)
            for (int depth = 0; depth < 3; ++depth) {
                ++cases;
                const std::string text = wrapped(a.before + k.value + a.after, depth);
                const std::string out = masked(text);
                const std::string at = std::string(k.what) + ", " + a.what + ", depth " + std::to_string(depth) + ": " + out;
                check(!has(out, k.probe), "goes out: " + at);
                check(masked(out) == out, "a second masking changes it: " + at + " -> " + masked(out));
                if (depth == 0) continue;
                std::string inner;
                check(unwrapped(out, depth, &inner), "the JSON can't be read: " + at);
                // What stands beside the value is still there. In JSON inside JSON a break and a word can look like a network path, which
                // is replaced as a whole, so only the first level is compared.
                // A long run is everything between two separators, as before, so the word joined to it by an escape is a part of it.
                const bool before = !inner.empty() && (inner.front() == 'x' || (k.value.size() == 300 && inner.rfind("[long token]", 0) == 0));
                if (depth == 1) check(before && (inner.back() == 'y' || (k.takesNextWord && a.escapeAfter)), "a neighbour is gone: " + at);
            }
    std::printf("mg5320_json_text: %d cases\n", cases);
}

// The rows of contracts/masking.md, and the edge cases of the spec. The texts are written as they are sent.
void rows() {
    struct Row {
        const char* text;
        const char* want;
        const char* person;
    };
    for (const Row& r : std::vector<Row>{
             {R"("soft\nGreta sings")", R"("soft\n[personal] sings")", "Greta"},
             {R"("\u0001Greta\t")", R"("\u0001[personal]\t")", "Greta"},
             {R"("\u000aGreta \u000AGreta")", R"("\u000a[personal] \u000A[personal]")", "Greta"},
             {R"("see \nina")", R"("see [personal]")", "Nina"},
             {R"("see \nina")", R"("see \n[personal]")", "ina"},
             {R"("DOMAIN\\nina")", R"("DOMAIN[personal]")", "Nina"},
             {R"("DOMAIN\\Greta")", R"("DOMAIN\\[personal]")", "Greta"},
             {R"("\nVelvet Lead")", R"("\nlead 1")", "Greta"},
             {R"("x \\nova")", R"("x \\npad 1")", "Greta"},
             {R"("Greta\\nova.mid")", R"("[personal]\\npad 1.mid")", "Greta"},
             {R"("see Greta\\songs\\trumpet solo.mid")", R"("see [personal][path] 1.mid")", "Greta"},
             {R"("\\\\quint\\songs\\nova.mid")", R"("[path] 1.mid")", "Greta"},
             {R"("/quint/C:\\Users\\a")", R"("[path]")", "Greta"},
             {R"("\nsk-qqqqqqqqqqqqqqqqqqqqqqqqqqqqfile:///ho)" R"(me/quint/x")", R"("\n[secret][path]")", "Greta"},
             {R"("\nsk-qqqqqqqqqqqqqqqqqqqqqqqqqqqq@quint.example.com")", R"("\n[email]")", "Greta"},
             {R"("\nmax_velocity")", R"("\nmax_velocity")", "Max"},
             {R"("\nmax_power")", R"("\n[personal]")", "max_power"},
             {R"("\nquint@example.com")", R"("\n[email]")", "Greta"},
             {R"("folder\tim@example.com")", R"("folder\n[email]")", "Greta"},
             {R"("\u0001quint@example.com")", R"("\n[email]")", "Greta"},
             {R"("see \"C:\\Users\\quint\\a.mid\"")", R"("see \"[path]\"")", "Greta"},
             {R"("C:\\Users\\quint\\a.mid")", R"("[path]")", "Greta"},
             {R"("\nC:\\Users\\quint\\a.mid x")", R"("\n[path] x")", "Greta"},
             {R"("x \\n:\\quint\\a.mid")", R"("x [path]")", "Greta"},
             {R"("\n/ho)" R"(me/quint/a")", R"("\n[path]")", "Greta"},
             {R"("x\\/ho)" R"(me/quint/a")", R"("x[path]")", "Greta"},
             {R"("x \/ho)" R"(me/quint/a")", R"("x [path]")", "Greta"},
             {R"("\\\\server\\quint\\a")", R"("[path]")", "Greta"},
             {R"("x\\file:///C:/quint/a.mid y")", R"("x[path] y")", "Greta"},
             {R"("x \file:///C:/quint/a.mid y")", R"("x [path] y")", "Greta"},
             {R"("see \"tab\\there\"")", R"("see \"tab[path]\"")", "Greta"},
             {R"("soft\n\\\\nas01\\\"")", R"("soft\n[path]\\\"")", "Greta"},
             {R"("\\nas01\\")", R"("[path]\\")", "Greta"},
             {R"("Bearer\nqqqqqqqqqqqqqqqq")", R"("[secret]")", "Greta"},
             {R"("Bearer\u000Aqqqqqqqqqqqqqqqq")", R"("[secret]")", "Greta"},
             {R"("Bearer\fqqqqqqqqqqqqqqqq")", R"("[secret]")", "Greta"},
             {R"("Greta api_key=\n")", R"("[personal] [secret]")", "Greta"},
             {R"("x \bearer qqqqqqqqqqqqqqqq y")", R"("x [secret] y")", "Greta"},
             {R"("x\\bearer qqqqqqqqqqqqqqqq y")", R"("x[secret] y")", "Greta"},
             {R"("{\"password\": \"quiet-quint\"}")", R"("{\"password\": \"[secret]\"}")", "Greta"},
             {R"("{\"password\": \"quiet-quint")", R"("{\"password\": \"[secret]\"")", "Greta"},
             {R"("{\"password\": \"quiet\\\"quint\\\\\", \"b\": 1}")", R"("{\"password\": \"[secret]\", \"b\": 1}")", "Greta"},
             {R"("x\\\"password\": \"quiet-quint\"")", R"("x\\\"password\": \"[secret]\"")", "Greta"},
             {R"("{\"title\": \"quiet-quint\"}")", R"("{\"title\": \"quiet-quint\"}")", "Greta"},
         }) {
        const std::string out = masked(r.text, r.person);
        check(out == r.want, std::string(r.text) + ", user name " + r.person + ": " + out + ", expected " + r.want);
        check(Json::parse(out).ok(), "the JSON can't be read: " + out);
        check(masked(out, r.person) == out, "a second masking changes it: " + out);
    }
    // FR-005: what stands before a track name or a listed secret stays masked when that begins with the letter of an escape, and so does
    // what is joined to a key or to a drive.
    const std::string key = "s" + std::string("k-") + std::string(40, 'q');
    for (const std::string& text :
         {std::string("\\\\quint\\file:///x"), std::string("\\\\quint\\nova\\a"), std::string("\\\\quint\\songs\\nova.mid"),
          std::string("quint\\nova.mid"), std::string("see quint\\songs\\trumpet solo.mid"), std::string("\\\\quint\\n-listed-secret\\a"),
          std::string("\\\\quint\\share\\n-listed-secret\\a"), std::string("quint\\n-listed-secret"), std::string("\\\\quint\\share\\/listed-slash/a"),
          "\n" + key + "file:///ho" "me/quint/x", "\n" + key + "@quint.example.com", std::string("/quint/C:\\\\Users\\\\a")})
        for (int depth = text.front() == '\n' ? 1 : 0; depth < 3; ++depth) {  // behind a real line break plain text is as it always was
            PrivacyPolicy p = policyFor(text.front() == 'q' || text.front() == 's' ? "quint" : "Greta");  // the user's name, else a folder or server
            p.secrets = {"n-listed-secret", "/listed-slash"};
            StructuredRequest r;
            r.model = "mock-model";
            r.songTracks = kTracks;
            r.turns = {{"user", wrapped(text, depth), {}, {}}};
            const std::string out = sanitizeRequest(r, p).turns.front().text;
            std::string inner;
            check(!has(out, "quint") && !has(out, "listed") && unwrapped(out, depth, &inner), "a value beside another one goes out: " + out);
        }
    // Only names that are taken out get the letter of an escape: a name put back into an answer keeps the backslash before it.
    const std::string back = replaceTrackNames("songs\\brass 1.mid", kTracks, true);
    check(back == "songs\\trumpet solo.mid", "a name put back into an answer: " + back);
    // JSON inside JSON, a name that begins with the letter of an escape: both levels can be read.
    for (const std::string text : {"x\nina y", "x \\nina y", "x\nnina y", "x nina\ny"}) {
        const std::string out = masked(wrapped(text, 2), "Nina");
        std::string inner;
        check(!has(out, "nina") && unwrapped(out, 2, &inner), "user name Nina, JSON inside JSON: " + out);
    }
    // FR-006: without a private value a text keeps its bytes, whatever escapes it holds.
    for (const std::string text : {R"({"a":"line\nnext\tword \"quoted\" C\/G 1\\4 \u0001 end\\"})", "a \\ b \\n c", "C/G, V/V, 4/4"}) check(masked(text) == text, "changed without a reason: " + masked(text));
}

class EchoProvider : public ModelProvider {
public:
    std::string answer;
    std::vector<StructuredRequest> got;
    std::string name() const override { return "echo"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return localCompatibleCapabilities(false); }
    StructuredResponse send(const StructuredRequest& r) override {
        got.push_back(r);
        return StructuredResponse{true, answer};
    }
};

// US1 scenario 7, SC-009: the program puts the real name back into an answer; the answer goes to the model again without it.
void answerSentAgain() {
    for (const std::string answer : {R"({"note":"first\nlead 1 is softer"})", R"({"note":"lead 1 is softer"})", "first\nlead 1 is softer"}) {
        EchoProvider model;
        model.answer = answer;
        PrivacyFilteredProvider layer(model, policyFor("Greta"));
        StructuredRequest r;
        r.model = "mock-model";
        r.songTracks = kTracks;
        r.turns = {{"user", "make Velvet Lead softer", {}, {}}};
        const auto back = layer.send(r);
        check(has(back.text, "Velvet Lead"), "the program gets the real name: " + back.text);
        r.turns.push_back({"assistant", back.text, {}, {}});
        r.turns.push_back({"user", "again", {}, {}});
        (void)layer.send(r);
        check(model.got.size() == 2 && !has(model.got.back().turns[0].text, "Velvet"), "the first message is masked");
        check(model.got.size() == 2 && model.got.back().turns[1].text == answer, "the answer sent again: " + model.got.back().turns[1].text);
    }
}
}  // namespace

MG_TEST_MAIN(mg5320_json_text_check) {
    table();
    rows();
    answerSentAgain();
    if (failures) {
        std::printf("mg5320_json_text_check: %d failures\n", failures);
        return 1;
    }
    std::printf("mg5320_json_text_check: OK\n");
    return 0;
}
