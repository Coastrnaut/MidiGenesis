// MG-3449: the send rights rule, Qt-free, with no provider at all (the transports' mock-provider rows are in
// tests/gui/test_send_rights.cpp). Cases: material of own, smf-import, song-text-import and no song; buildVerbRequest
// sets the material for Ask and not for Create, and the request text does not depend on it; checkSend refuses imported
// material with no confirmation, another request's hash or another statement version, and passes a matching one; the
// record line holds only hashes, origin, statement, route and time; a record that cannot be written is refused.
// MG-4036: any non-empty source is imported (an unknown origin too); the song key; the run's rights book covers only the
// same song, origin and statement (planted: a book that ignores the song key lets a grant for A cover B); checkRequest;
// the song record line; the tagging provider puts the material on every forwarded request.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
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
    EXPECT(sr::materialOf(&other).imported() && sr::materialOf(&other).origin == "generator");  // MG-4036: unknown origin = imported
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

// ---- MG-4036 ----

// The rule a book must keep: a grant covers only its own song (and origin and statement).
template <typename Covers>
bool keepsSongsApart(Covers covers) {
    const sr::Material a{"smf-import", "ha", "song:A"}, b{"smf-import", "hb", "song:B"}, aText{"song-text-import", "ha", "song:A"};
    return covers(a) && !covers(b) && !covers(aText);
}

void bookCase(const fs::path& work) {
    const Composition smf = song("smf-import");
    const sr::Material byId = sr::materialOf(&smf, "h", "W1");
    EXPECT(byId.songKey == "song:W1");
    EXPECT(sr::materialOf(&smf, "h").songKey == "score:h");
    EXPECT(sr::materialOf(&smf).songKey.empty());
    const Composition mine = song("");
    EXPECT(sr::materialOf(&mine, "h", "W1").songKey.empty());

    sr::RightsBook book;
    const sr::Material a{"smf-import", "ha", "song:A"}, b{"smf-import", "hb", "song:B"}, own{"", "h", "song:O"};
    EXPECT(book.covers(own) && !book.covers(a));
    book.grant(a, "Claude API", 1);
    EXPECT(book.size() == 1);
    EXPECT(keepsSongsApart([&](const sr::Material& m) { return book.covers(m); }));
    const sr::Material noKey{"smf-import", "h", ""};
    book.grant(noKey, "r", 1);  // nothing to tie it to: not kept, never covers
    book.grant(own, "r", 1);    // own material needs no grant
    EXPECT(book.size() == 1 && !book.covers(noKey));
    // Planted fault: a book that compares the origin only lets a grant for A cover B.
    const auto originOnly = [&](const sr::Material& m) { return !m.imported() || m.origin == a.origin; };
    const bool caught = !keepsSongsApart(originOnly);
    EXPECT(caught);
    std::printf("planted fault (a grant for song A covers song B): %s\n", caught ? "caught" : "MISSED");

    // Reader gap (AC-2): two imports into one workspace share the song key; the import mark keeps them apart, an edit of
    // an import keeps its mark, and an import that cannot be told apart (no mark) is covered only at the same score.
    {
        sr::importMarks().clear();
        const std::string m1 = sr::newImportMark(), m2 = sr::newImportMark();
        EXPECT(m1.size() == 32 && m2.size() == 32 && m1 != m2);
        sr::importMarks().remember("h1", m1);
        sr::importMarks().remember("h2", m2);
        const sr::Material i1 = sr::materialOf(&smf, "h1", "W"), i2 = sr::materialOf(&smf, "h2", "W");
        EXPECT(i1.importMark == m1 && i2.importMark == m2 && i1.songKey == i2.songKey);
        EXPECT(sr::materialOf(&smf, "h-unknown", "W").importMark.empty());
        sr::importMarks().remember("h1", m2);  // the newest import of the same notes
        EXPECT(sr::importMarks().markOf("h1") == m2);
        sr::importMarks().clear();
        sr::RightsBook marks;
        marks.grant(i1, "r", 1);
        sr::Material edited1 = i1;
        edited1.scoreHash = "h1-edited";
        EXPECT(marks.covers(i1) && marks.covers(edited1) && !marks.covers(i2));
        const sr::Material plain{"smf-import", "hp", "song:W"};
        sr::Material plainEdited = plain;
        plainEdited.scoreHash = "hp-edited";
        EXPECT(!marks.covers(plain));
        marks.grant(plain, "r", 1);
        EXPECT(marks.covers(plain) && !marks.covers(plainEdited) && !marks.covers(i2));
        // Planted fault: the rule before the reader's finding (song key and origin only) lets the first import's Yes cover the second.
        const auto keyOnly = [&](const sr::Material& m) { return m.songKey == i1.songKey && m.origin == i1.origin; };
        const bool caughtMark = keyOnly(i2) && !marks.covers(i2);
        EXPECT(caughtMark);
        std::printf("planted fault (a grant ignores the import mark): %s\n", caughtMark ? "caught" : "MISSED");
        const std::string markLine = sr::songRecordLine(i1, "r", 1).dump();
        EXPECT(markLine.find("\"import_mark\":\"" + i1.importMark + "\"") != std::string::npos);
    }

    EXPECT(sr::checkRequest(std::nullopt, book).ok());
    EXPECT(sr::checkRequest(own, book).ok());
    EXPECT(sr::checkRequest(a, book).ok());
    const auto refused = sr::checkRequest(b, book);
    EXPECT(!refused.ok() && refused.error().code == sr::kUnconfirmedCode);
    EXPECT(!sr::checkRequest(noKey, book).ok());
    book.clear();
    EXPECT(!sr::checkRequest(a, book).ok());

    const std::string line = sr::songRecordLine(a, "Claude API", 7).dump();
    EXPECT(line.find("\"schema\":\"mg.send_rights/1\"") != std::string::npos && line.find("\"song_key\":\"song:A\"") != std::string::npos &&
           line.find("\"score_hash\":\"ha\"") != std::string::npos && line.find("\"route\":\"Claude API\"") != std::string::npos &&
           line.find("\"statement\":\"send-rights-v1\"") != std::string::npos);
    const fs::path dir = work / "song_records";
    std::error_code ec;
    fs::remove_all(dir, ec);
    EXPECT(sr::appendSongRecord(dir, a, "r", 1).ok());
    std::ifstream in(dir / "send-rights.jsonl");
    std::stringstream ss;
    ss << in.rdbuf();
    EXPECT(ss.str().find("song:A") != std::string::npos);
    fs::create_directories(work, ec);
    { std::ofstream(work / "blocker2") << "x"; }
    const auto bad = sr::appendSongRecord(work / "blocker2" / "sub", a, "r", 1);
    EXPECT(!bad.ok() && bad.error().code == sr::kRecordFailedCode);

    // The tagging provider: every forwarded request carries the material; the inner request text is unchanged.
    auto inner = std::make_shared<ai::ScriptedModelProvider>("stand-in", ai::ProviderCapabilities{},
                                                             std::vector<ai::StructuredResponse>(2));
    sr::MaterialTaggingProvider tag(inner, a);
    ai::StructuredRequest req;
    req.system = "sys";
    req.turns.push_back(ai::ChatTurn{"user", "notes", {}, {}});
    (void)tag.send(req);
    EXPECT(inner->calls() == 1 && inner->lastRequest().material && inner->lastRequest().material->songKey == "song:A");
    EXPECT(inner->lastRequest().system == "sys" && inner->lastRequest().turns.size() == 1 && inner->lastRequest().turns[0].text == "notes");
    EXPECT(!req.material);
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
    bookCase(work);
    if (g_fail) return 1;
    std::printf("send_rights_check: OK (%s)\n", which.c_str());
    return 0;
}
