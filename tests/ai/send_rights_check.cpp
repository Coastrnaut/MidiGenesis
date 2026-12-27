// MG-3449: the send rights rule, Qt-free, with no provider at all (the transports' mock-provider rows are in
// tests/gui/test_send_rights.cpp). Cases: material of own, smf-import, song-text-import and no song; buildVerbRequest
// sets the material for Ask and not for Create, and the request text does not depend on it; checkSend refuses imported
// material with no confirmation, another request's hash or another statement version, and passes a matching one; the
// record line holds only hashes, origin, statement, route and time; a record that cannot be written is refused.
// MG-4036: any non-empty source is imported (an unknown origin too); the song key; the run's rights book covers only the
// same song, origin and statement (planted: a book that ignores the song key lets a grant for A cover B); checkRequest;
// the song record line; the tagging provider puts the material on every forwarded request.
// MG-4036, reader round 3: a song built from an imported one keeps its origin on every way that keeps notes of it: a plan
// compiled over a locked track, the workbench, a revised plan with another tempo, a merge and its answered conflicts, a
// song from an 8-bar source, an accompaniment, clips, a crossover, a comp of takes, pasted notes and a score sent in by
// another program. A song whose origin cannot be read counts as imported. An own song gets no origin on any of them.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <future>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/send_rights.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/arrange/clip_form.h"
#include "midigenesis/arrange/song_from_source.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/random.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/core/score.h"
#include "midigenesis/evolution/crossover_catalog.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/generators/harmonize.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/pianoroll/clipboard.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/take_comp.h"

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
    // Ruling 368: another program uses the file: it waits no longer than told, writes nothing and says that nothing was sent.
    {
        std::promise<bool> taken;
        std::promise<void> done;
        std::thread holder([&] {
            mg::platform::NamedProcessLock lock(mg::recordLockName(dir / sr::kFileName));
            taken.set_value(lock.acquire(true));
            done.get_future().wait();
        });
        EXPECT(taken.get_future().get());
        const auto from = std::chrono::steady_clock::now();
        const auto busy = sr::appendRecord(dir, imp, c, "route", std::chrono::milliseconds(300));
        const auto busySong = sr::appendSongRecord(dir, imp, "route", 1, std::chrono::milliseconds(300));
        const auto took = std::chrono::steady_clock::now() - from;
        done.set_value();
        holder.join();
        EXPECT(!busy.ok() && busy.error().code == sr::kRecordFailedCode && busy.error().message.find("nothing was sent") != std::string::npos);
        EXPECT(!busySong.ok() && busySong.error().code == sr::kRecordFailedCode);
        EXPECT(took < std::chrono::seconds(5));
        EXPECT(readAll(dir / sr::kFileName) == text);
    }
    // a folder that cannot be made (a file is in the way): refused, nothing written
    fs::create_directories(work, ec);
    { std::ofstream(work / "blocker") << "x"; }
    auto bad = sr::appendRecord(work / "blocker" / "sub", imp, c, "route");
    EXPECT(!bad.ok() && bad.error().code == sr::kRecordFailedCode);
    const std::string q = sr::questionText(imp, "Claude API", "Song A");
    EXPECT(q.find("song text") != std::string::npos && q.find("Claude API") != std::string::npos && q.find("Song A") != std::string::npos);
    EXPECT(sr::questionText(sr::Material{"smf-import", ""}, "r", "s").find("MIDI file") != std::string::npos);
    // MG-4036, reader round 3: the last sentences say what the Yes covers: this send (the AI verbs tab), or the song for the
    // run, where the AI verbs tab still asks.
    EXPECT(q.find("You are asked again for each send.") != std::string::npos && q.find("until you close MidiGenesis") == std::string::npos);
    const std::string run = sr::questionText(imp, "Claude API", "Song A", sr::YesCovers::ThisRun);
    EXPECT(run.find("until you close MidiGenesis") != std::string::npos && run.find("with any AI you connect") != std::string::npos);
    EXPECT(run.find("The AI verbs tab still asks for each send.") != std::string::npos);
    EXPECT(run.find("You are asked again for each send.") == std::string::npos);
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

// ---- reader round 3: the origin of a song built from an imported one ----

const char* kOriginPlan =
    "MGL 1\nCOMPOSITION \"Origin\"\nPPQ 480\nTEMPO 120\nKEY C_MAJOR\nMETER 4/4\nSECTION A 8 BARS\n"
    "HARMONY { C | Am | F | G | C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

std::string originOf(const Composition& c) { return sr::materialOf(&c, "h", "W").origin; }

// One way that builds a song: made from an imported song it must ask, made from the person's own song it must not.
void expectWay(const char* way, const Composition& fromImport, const Composition& fromOwn) {
    const bool kept = originOf(fromImport) == "smf-import";
    const bool own = originOf(fromOwn).empty() && !fromOwn.metadata.count(kSourceKey);
    std::printf("origin kept, %s: %s; own song stays own: %s\n", way, kept ? "yes" : "NO", own ? "yes" : "NO");
    if (!kept || !own) ++g_fail;
}

std::optional<mgl::Project> compiled(const std::string& text, const Composition* base = nullptr, std::uint64_t seed = 3) {
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = seed;
    o.base = base;
    auto r = mgl::compile(*parsed.document, o);
    if (!r.ok()) return std::nullopt;
    return mgl::Project{*parsed.document, *r.composition};
}

Composition asImport(Composition c) {
    c.metadata[kSourceKey] = "smf-import";
    return c;
}

// The song with the first note of its first track `by` steps louder or softer (away from the edge of the range).
Composition changed(Composition c, int by) {
    Note& n = c.tracks[0].notes[0];
    n.velocity += n.velocity > 64 ? -by : by;
    return c;
}

void unreadableOriginCase() {
    // A source that is there but says nothing: an empty text, or no text at all (read as empty). It counts as imported.
    Composition empty = song("");
    empty.metadata[kSourceKey] = "";
    const sr::Material none = sr::materialOf(&empty, "h", "W");
    const sr::RightsBook book;
    EXPECT(none.imported());
    EXPECT(!sr::checkRequest(none, book).ok());
    EXPECT(sr::questionText(none, "r", "s").find("imported from a file") != std::string::npos);
    Json j = toJson(song("smf-import"));
    Json meta = j["metadata"];
    meta[kSourceKey] = Json(7);
    j["metadata"] = meta;
    const auto read = compositionFromJson(j);
    EXPECT(read.ok());
    if (read.ok()) EXPECT(sr::materialOf(&read.value(), "h", "W").imported());
}

void planWays(const mgl::Project& own) {
    // A plan applied over a locked track: the compiler, and the workbench (the MGL tab, a workspace's compile).
    Composition locked = own.score;
    locked.tracks[1].locked = true;
    const Composition lockedImport = asImport(locked);
    const auto a = compiled(kOriginPlan, &lockedImport, 9);
    const auto b = compiled(kOriginPlan, &locked, 9);
    EXPECT(a && b);
    if (a && b) expectWay("a plan compiled over a locked track", a->score, b->score);
    const auto wa = orch::wb::loadPlan(kOriginPlan, 9, &lockedImport);
    const auto wb = orch::wb::loadPlan(kOriginPlan, 9, &locked);
    EXPECT(wa.ok() && wb.ok());
    if (wa.ok() && wb.ok()) expectWay("the workbench over a locked track", *wa.composition, *wb.composition);
    Composition marked = lockedImport;
    marked.metadata[kSourceRightsKey] = kOwnedShareable;
    const auto m = compiled(kOriginPlan, &marked, 9);
    EXPECT(m && m->score.metadata.count(kSourceRightsKey) && m->score.metadata.at(kSourceRightsKey) == kOwnedShareable);
    // With no lock the workbench compiles the plan alone: no note of the import is kept, so the song is the plan's.
    const Composition plainImport = asImport(own.score);
    const auto alone = orch::wb::loadPlan(kOriginPlan, 9, &plainImport);
    EXPECT(alone.ok());
    if (alone.ok()) EXPECT(originOf(*alone.composition).empty());

    // A revised plan with another tempo is compiled without the base (its time map differs); it is still this song.
    const auto revise = [](mgl::Project p) -> std::optional<Composition> {
        auto made = orch::CompositionState::create(std::move(p));
        if (!made.ok()) return std::nullopt;
        std::string text = kOriginPlan;
        text.replace(text.find("TEMPO 120"), 9, "TEMPO 100");
        auto parsed = mgl::parseText(text);
        if (!parsed.ok()) return std::nullopt;
        auto r = orch::requestOn(*made.state->current(), "lead_composer", orch::ChangeKind::PlanRevision);
        r.plan = *parsed.document;
        const auto staged = made.state->stage(r);
        if (!staged.ok()) return std::nullopt;
        const auto result = made.state->pendingResult(staged.pending->id);
        if (!result) return std::nullopt;
        return result->project.score;
    };
    const auto ra = revise(mgl::Project{own.plan, asImport(own.score)});
    const auto rb = revise(own);
    EXPECT(ra && rb);
    if (ra && rb) expectWay("a revised plan with another tempo", *ra, *rb);
}

void mergeWays(const Composition& own) {
    const auto env = [](const Composition& c) { return ws::envelopeFromScore(c).value(); };
    const Composition theirs = changed(own, 1), mine = changed(own, 2);
    const ws::RevisionEnvelope base = env(own);
    ws::MergeScope oneTrack;
    oneTrack.tracks = {own.tracks[0].id};
    const auto a = ws::mergeEnvelopes(&base, env(own), env(asImport(theirs)), oneTrack);
    const auto b = ws::mergeEnvelopes(&base, env(own), env(theirs), oneTrack);
    EXPECT(a.ok() && b.ok());
    if (a.ok() && b.ok()) {
        EXPECT(!a.value().applied.empty());
        expectWay("a merge of one track", a.value().proposed.score, b.value().proposed.score);
    }
    // Nothing of the other version is taken: the song stays the person's own.
    ws::MergeScope other;
    other.tracks = {own.tracks[1].id};
    const auto none = ws::mergeEnvelopes(&base, env(own), env(asImport(theirs)), other);
    EXPECT(none.ok());
    if (none.ok()) EXPECT(none.value().applied.empty() && originOf(none.value().proposed.score).empty());
    // A conflict answered with the other version, and one answered with the current one.
    const auto ca = ws::mergeEnvelopes(&base, env(mine), env(asImport(theirs)), oneTrack);
    const auto cb = ws::mergeEnvelopes(&base, env(mine), env(theirs), oneTrack);
    const bool asked = ca.ok() && cb.ok() && ca.value().conflicts.size() == 1 && cb.value().conflicts.size() == 1;
    EXPECT(asked);
    if (!asked) return;
    const auto answer = [](const ws::StagedMerge& m, ws::ConflictChoice choice) {
        return ws::resolveConflicts(m, {{ws::conflictRows(m).front().key, choice, std::nullopt}});
    };
    const auto ta = answer(ca.value(), ws::ConflictChoice::TakeIncoming);
    const auto tb = answer(cb.value(), ws::ConflictChoice::TakeIncoming);
    EXPECT(ta.ok() && tb.ok());
    if (ta.ok() && tb.ok()) expectWay("a conflict answered with the other version", ta.value().proposed.score, tb.value().proposed.score);
    const auto keep = answer(ca.value(), ws::ConflictChoice::KeepCurrent);
    EXPECT(keep.ok());
    if (keep.ok()) EXPECT(originOf(keep.value().proposed.score).empty());
}

void buildWays(const Composition& own) {
    const Composition foreign = asImport(own);
    // A song from an 8-bar source, and its repeated arm.
    arrange::SourceSection part;
    part.label = "Verse";
    part.bars = 8;
    part.roles = {TrackRole::Lead, TrackRole::Bass};
    arrange::SongFromSourceRequest req;
    req.sections = {part};
    req.requestedBars = 8;
    req.source = foreign;
    const auto sa = arrange::songFromSource(req);
    req.source = own;
    const auto sb = arrange::songFromSource(req);
    EXPECT(sa.ok() && sb.ok());
    if (sa.ok() && sb.ok()) expectWay("a song from an 8-bar source", sa.value(), sb.value());
    expectWay("an 8-bar source repeated", arrange::repeatOnly(foreign, {part}), arrange::repeatOnly(own, {part}));
    // An accompaniment keeps the played part.
    const auto pa = gen::accompanyPlayedPart(foreign, foreign.tracks[0].id);
    const auto pb = gen::accompanyPlayedPart(own, own.tracks[0].id);
    EXPECT(pa.ok() && pb.ok());
    if (pa.ok() && pb.ok()) expectWay("an accompaniment for a played part", pa.value(), pb.value());
    // Clips of another version in the person's own song.
    const std::vector<arrange::FormSlot> form{arrange::FormSlot{"a", "verse", ""}};
    const arrange::ClipSource fromImport{"a", foreign, 0, 4}, fromOwn{"a", own, 0, 4}, notUsed{"b", foreign, 0, 4};
    const auto fa = arrange::arrangeClips(own, {fromImport}, form);
    const auto fb = arrange::arrangeClips(own, {fromOwn}, form);
    EXPECT(fa.ok() && fb.ok());
    if (fa.ok() && fb.ok()) expectWay("clips of an imported version", fa.value().song, fb.value().song);
    const auto unused = arrange::arrangeClips(own, {fromOwn, notUsed}, form);
    EXPECT(unused.ok());
    if (unused.ok()) EXPECT(originOf(unused.value().song).empty());
    // A crossover: the child has the origin exactly when a section came from the imported parent.
    int fromB = 0;
    for (std::uint64_t seed = 1; seed <= 12; ++seed) {
        RandomStream rng(seed);
        const auto x = evo::crossover(own, foreign, rng);
        EXPECT(x.ok());
        if (!x.ok()) break;
        const auto& log = x.value().log;
        const bool took = std::any_of(log.begin(), log.end(), [](const std::string& l) { return l.find("from parent B") != std::string::npos; });
        fromB += took ? 1 : 0;
        EXPECT((originOf(x.value().child) == "smf-import") == took);
    }
    EXPECT(fromB > 0);
    RandomStream ra(5), rb(5);
    const auto ka = evo::crossoverWithProvenance(own, "a", asImport(changed(own, 1)), "b", evo::CrossoverKind::Phrase, ra);
    const auto kb = evo::crossoverWithProvenance(own, "a", changed(own, 1), "b", evo::CrossoverKind::Phrase, rb);
    EXPECT(ka.ok() && kb.ok());
    if (ka.ok() && kb.ok()) expectWay("a crossover with an imported song", ka.value().child, kb.value().child);
    // Notes copied in an imported song and pasted into the person's own.
    const auto paste = [&own](const Composition& from) {
        Composition to = own;
        const StableId track = own.tracks[0].id;
        roll::EditScope scope;
        scope.tracks = {track};
        const auto clip = roll::copyNotes(from, {roll::NoteTarget{from.tracks[0].notes[0].id, track}});
        EXPECT(clip.ok());
        if (!clip.ok()) return to;
        const auto edit = roll::pasteEdit(to, clip.value(), 2, roll::TrackMapping{}, scope);
        EXPECT(edit.ok());
        if (edit.ok()) EXPECT(roll::applyEdit(to, edit.value(), scope).ok());
        return to;
    };
    expectWay("notes pasted from an imported song", paste(foreign), paste(own));
}

void workspaceWays(const Composition& own) {
    // A comp of takes: a part of an imported take goes into the person's own song.
    const auto comp = [&own](bool imported) -> std::optional<Composition> {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "takes").take();
        auto main = ws::DocumentBridge::attach(svc).take();
        if (!main.edit(own, "start").ok()) return std::nullopt;
        int by = 0;
        for (const char* name : {"take 1", "take 2"}) {
            if (!svc.createBranch(name, ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return std::nullopt;
            auto b = ws::DocumentBridge::attach(svc, name).take();
            const Composition c = changed(own, ++by);
            if (!b.edit(imported ? asImport(c) : c, name).ok()) return std::nullopt;
        }
        auto t = ws::TakeComp::start(svc, "main", {"take 1", "take 2"});
        if (!t.ok() || !originOf(t.value().comp()).empty()) return std::nullopt;
        if (!t.value().pick(1, own.tracks[0].id, 0, 1).ok()) return std::nullopt;
        return t.value().comp();
    };
    const auto a = comp(true);
    const auto b = comp(false);
    EXPECT(a && b);
    if (a && b) expectWay("a comp with a part of an imported take", *a, *b);
    // A whole score sent in for a song (`studio do change.commit`): leaving the origin out does not make the song own.
    const auto sent = [&own](bool imported) -> std::optional<Composition> {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "sent").take();
        auto main = ws::DocumentBridge::attach(svc).take();
        if (!main.edit(imported ? asImport(own) : own, "start").ok()) return std::nullopt;
        const Composition next = changed(own, 1);  // no origin
        Json p = Json::object();
        p["branch"] = Json("main");
        p["base"] = Json(main.token());
        p["kind"] = Json("manual_edit");
        p["reason"] = Json("sent score");
        p["score"] = toJson(next);
        Json req = Json::object();
        req["schema"] = Json(ws::kCommandSchema);
        req["command"] = Json("change.commit");
        req["params"] = p;
        const Json done = ws::executeCommand(svc, req, ws::Actor::user());
        const auto head = svc.snapshot("main");
        if (!done["ok"].asBool() || !head.ok()) {
            std::printf("change.commit: %s\n", done.dump().c_str());
            return std::nullopt;
        }
        return head.value().envelope.score;
    };
    const auto sa = sent(true);
    const auto sb = sent(false);
    EXPECT(sa && sb);
    if (sa && sb) expectWay("a score sent in without its origin", *sa, *sb);
}

void originCase() {
    unreadableOriginCase();
    const auto own = compiled(kOriginPlan);
    const bool ready = own && own->score.tracks.size() == 2 && !own->score.tracks[0].notes.empty() && !own->score.tracks[1].notes.empty();
    EXPECT(ready);
    if (!ready) return;
    planWays(*own);
    mergeWays(own->score);
    buildWays(own->score);
    workspaceWays(own->score);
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
    originCase();
    if (g_fail) return 1;
    std::printf("send_rights_check: OK (%s)\n", which.c_str());
    return 0;
}
