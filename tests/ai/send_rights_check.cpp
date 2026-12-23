// MG-3449: the send rights rule, Qt-free, with no provider at all (the transports' mock-provider rows are in
// tests/gui/test_send_rights.cpp). Cases: material of own, smf-import, song-text-import and no song; buildVerbRequest
// sets the material for Ask and not for Create, and the request text does not depend on it; checkSend refuses imported
// material with no confirmation, another request's hash or another statement version, and passes a matching one; the
// record line holds only hashes, origin, statement, route and time; a record that cannot be written is refused.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/ai/send_rights.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/provenance_rights.h"

namespace fs = std::filesystem;
using namespace mg;
namespace sr = mg::ai::sendrights;
namespace v = mg::ai::verbs;

namespace {

int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

Composition song(const std::string& source) {
    Composition c;
    Track t;
    t.id = 1;
    t.name = "Piano";
    Note n;
    n.id = 2;
    n.start = 0;
    n.duration = 480;
    n.pitch = 60;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    if (!source.empty()) c.metadata[kSourceKey] = source;
    return c;
}

void materialCase() {
    const Composition own = song("");
    const Composition smf = song("smf-import");
    const Composition text = song("song-text-import");
    const Composition other = song("generator");
    EXPECT(!sr::materialOf(nullptr).imported());
    EXPECT(!sr::materialOf(&own).imported());
    EXPECT(!sr::materialOf(&other).imported());
    EXPECT(sr::materialOf(&smf, "h").origin == "smf-import" && sr::materialOf(&smf, "h").scoreHash == "h");
    EXPECT(sr::materialOf(&text).origin == "song-text-import");
    // a study rights marking is not a send confirmation: still imported
    Composition marked = smf;
    marked.metadata[kSourceRightsKey] = kOwnedShareable;
    EXPECT(sr::materialOf(&marked).imported());
}

void requestCase() {
    const Composition smf = song("smf-import");
    v::VerbInput ask;
    ask.privateMarks = [] { return mg::PrivateMarks{}; };
    ask.verb = v::Verb::Ask;
    ask.sentence = "what key is this in?";
    ask.song = &smf;
    auto r = v::buildVerbRequest(ask);
    EXPECT(r.ok() && r.value().request);
    if (r.ok() && r.value().request) {
        const auto& req = *r.value().request;
        EXPECT(req.material.origin == "smf-import");
        EXPECT(req.material.scoreHash == req.baseScoreHash && !req.baseScoreHash.empty());
        EXPECT(!req.rights);  // never set by preparation
        EXPECT(req.text.find("send-rights") == std::string::npos);  // the request text names nothing of this feature
        // FR-009: the same input prepared twice gives the same bytes; the material is not part of them
        auto again = v::buildVerbRequest(ask);
        EXPECT(again.ok() && again.value().request && again.value().request->text == req.text);
    }
    const Composition own = song("");
    ask.song = &own;
    auto o = v::buildVerbRequest(ask);
    EXPECT(o.ok() && o.value().request && !o.value().request->material.imported());
    v::VerbInput create;
    create.privateMarks = [] { return mg::PrivateMarks{}; };
    create.verb = v::Verb::Create;
    create.sentence = "a short song in C major";
    auto c = v::buildVerbRequest(create);
    EXPECT(c.ok() && c.value().request && !c.value().request->material.imported());
}

void checkCase() {
    sr::Material own;
    sr::Material imp{"smf-import", "score"};
    EXPECT(sr::checkSend(own, std::nullopt, "abc").ok());
    auto none = sr::checkSend(imp, std::nullopt, "abc");
    EXPECT(!none.ok() && none.error().code == sr::kUnconfirmedCode);
    sr::Confirmation c;
    c.requestTextSha256 = "abc";
    c.at = 1;
    EXPECT(sr::checkSend(imp, c, "abc").ok());
    auto other = sr::checkSend(imp, c, "abd");
    EXPECT(!other.ok() && other.error().code == sr::kUnconfirmedCode);
    EXPECT(!sr::checkSend(imp, c, "").ok());
    sr::Confirmation old = c;
    old.statementVersion = "send-rights-v0";
    EXPECT(!sr::checkSend(imp, old, "abc").ok());
}

std::string readAll(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

void recordCase(const fs::path& work) {
    sr::Material imp{"song-text-import", "score-hash"};
    sr::Confirmation c;
    c.requestTextSha256 = "req-hash";
    c.at = 1766300000;
    const Json line = sr::recordLine(imp, c, "Claude API m (key studio) mock");
    EXPECT(line["schema"].asString() == sr::kSchema);
    EXPECT(line["origin"].asString() == "song-text-import");
    EXPECT(line["score_hash"].asString() == "score-hash");
    EXPECT(line["request_sha256"].asString() == "req-hash");
    EXPECT(line["statement"].asString() == sr::kStatementVersion);
    EXPECT(line["at"].asInt() == 1766300000);
    EXPECT(line.asObject().size() == 7);  // nothing else: no notes, no request text, no key
    std::error_code ec;
    fs::remove_all(work, ec);
    const fs::path dir = work / "projects" / "p1";
    EXPECT(sr::appendRecord(dir, imp, c, "route").ok());
    EXPECT(sr::appendRecord(dir, imp, c, "route").ok());
    const std::string text = readAll(dir / sr::kFileName);
    EXPECT(std::count(text.begin(), text.end(), '\n') == 2);
    // a folder that cannot be made (a file is in the way): refused, nothing written
    fs::create_directories(work, ec);
    { std::ofstream(work / "blocker") << "x"; }
    auto bad = sr::appendRecord(work / "blocker" / "sub", imp, c, "route");
    EXPECT(!bad.ok() && bad.error().code == sr::kRecordFailedCode);
    const std::string q = sr::questionText(imp, "Claude API", "Song A");
    EXPECT(q.find("song text") != std::string::npos && q.find("Claude API") != std::string::npos && q.find("Song A") != std::string::npos);
    EXPECT(sr::questionText(sr::Material{"smf-import", ""}, "r", "s").find("MIDI file") != std::string::npos);
}

}  // namespace

MG_TEST_MAIN_ARGS(send_rights_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    const fs::path work = argc > 2 ? fs::path(argv[2]) : fs::temp_directory_path() / "mg_send_rights_check";
    if (which != "all") {
        std::printf("usage: send_rights_check all [work folder]\n");
        return 2;
    }
    materialCase();
    requestCase();
    checkCase();
    recordCase(work);
    if (g_fail) return 1;
    std::printf("send_rights_check: OK (%s)\n", which.c_str());
    return 0;
}
