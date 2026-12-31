// MG-4340: what leaves a song with private parts says so, and comes back private. One case for each argument.
//   text    plan and chart text carry the line, keep it, and make the song private that is written from them
//   import  a MIDI file over a song with private parts needs an answer
//   album   every plan that an album export writes from a song with private parts carries the line
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "midigenesis/composer/album.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/midi_reimport.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/service.h"
#include "private_canary.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
namespace pc = private_canary;

std::string code(const auto& r) { return r.ok() ? std::string() : r.error().code; }
std::string fileText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

int exportedText(const std::string& planPath, const std::string& chartPath) {
    // Plan text of a song: the line is there only when something is marked, and the rest is the same.
    const auto open = mgl::formatText(*mgl::decompile(pc::song()).document);
    const auto closed = mgl::formatText(*mgl::decompile(pc::withParts()).document);
    CHECK(open.ok() && closed.ok());
    CHECK(!isPrivateText(*open.text) && *closed.text == withPrivateLine(*open.text));
    CHECK(withoutPrivateLine(*closed.text) == *open.text);
    // Formatting keeps it, also when it is not the first line; JSON can't say it and is refused.
    const std::string plan = fileText(planPath);
    CHECK(!plan.empty() && !isPrivateText(plan));
    const auto plain = mgl::formatSource(plan, mgl::OutputForm::Text);
    const auto again = mgl::formatSource(plan + "\n" + std::string(kPrivateTextLine) + "\n", mgl::OutputForm::Text);
    CHECK(plain.ok() && again.ok() && *again.text == withPrivateLine(*plain.text));
    CHECK(mgl::formatSource(plan, mgl::OutputForm::Json).ok() && !mgl::formatSource(withPrivateLine(plan), mgl::OutputForm::Json).ok());
    // A song compiled from it is private as a whole; from the text without the line every byte is as before.
    const auto document = mgl::parseText(plan).document;
    const auto privateDocument = mgl::parseText(withPrivateLine(plan)).document;
    CHECK(document && privateDocument && !document->privateText && privateDocument->privateText);
    const auto song = mgl::compile(*document, {});
    const auto privateSong = mgl::compile(*privateDocument, {});
    CHECK(song.ok() && privateSong.ok() && !hasPrivateMarks(*song.composition));
    CHECK(privateMarksOf(*privateSong.composition).state == PrivateState::Whole);
    CHECK(toJson(withoutPrivateMarks(*privateSong.composition)).dump() == toJson(*song.composition).dump());
    // Inside the song the marks say it, not the kept text: a removed mark leaves nothing behind.
    const auto base = envelopeFromScore(pc::song()).value();
    auto stored = compiledEnvelope(base, *privateDocument, *privateSong.composition);
    CHECK(stored.ok() && hasPrivateMarks(stored->score));
    CHECK(!isPrivateText(stored->score.metadata.at(kPlanMirrorKey)) && isPrivateText(planViewOf(stored.value()).planText));
    stored->score = withoutPrivateMarks(stored->score);
    CHECK(!isPrivateText(planViewOf(stored.value()).planText));
    // The same for a chart.
    const std::string chart = fileText(chartPath);
    CHECK(!chart.empty());
    MemoryWorkspaceStore store;
    auto s = WorkspaceService::create(store, "Yard");
    CHECK(s.ok());
    const auto imported = chartproj::importChart(s.value(), "main", withPrivateLine(chart), chart::Dialect::Industrial, "test-writer", Actor::user());
    CHECK(imported.ok());
    auto head = s->snapshot("main");
    CHECK(privateMarksOf(head->envelope.score).state == PrivateState::Whole);
    CHECK(chartproj::chartSourceOf(head->envelope.score).value() == chart);
    // What the person reads beside a file.
    CHECK(privateFileNote(privateMarksOf(pc::song())).empty());
    for (const auto& c : {pc::withParts(), pc::whole(), pc::unreadable()}) {
        const auto note = privateFileNote(privateMarksOf(c));
        CHECK(note.find("private") != std::string::npos && pc::foundIn(note).empty());
    }
    return 0;
}

int importFile(const std::string& folder) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(folder), ec);
    const std::string file = folder + "/edited.mid";
    Composition edited = pc::song();
    edited.tracks[0].notes[0].pitch += 3;
    CHECK(midi::writeFileAtomic(file, midi::writeSmf(midi::compositionToSmf(edited))).ok());
    for (const bool priv : {false, true}) {
        MemoryWorkspaceStore store;
        auto s = WorkspaceService::create(store, "Yard");
        CHECK(s.ok());
        ChangeRequest r;
        r.branch = "main";
        auto head = s->snapshot("main");
        r.baseToken = head->token.str();
        r.proposed = envelopeFromScore(priv ? pc::withParts() : pc::song()).value();
        r.reason = "test";
        CHECK(s->commit(r, Actor::user()).ok());
        const auto before = s->snapshot("main")->revision.sequence;
        if (priv) {
            CHECK(code(reimportMidi(s.value(), file, "main", Actor::user())) == "private.import");
            CHECK(s->snapshot("main")->revision.sequence == before);
        }
        CHECK(reimportMidi(s.value(), file, "main", Actor::user(), priv).ok());
        auto after = s->snapshot("main");
        const auto marks = privateMarksOf(after->envelope.score);
        CHECK(marks.any() == priv);
        for (const auto& t : after->envelope.score.tracks) CHECK(isPrivatePlace(marks, t.id, 0, 1) == priv);
    }
    return 0;
}

int albumFiles(const std::string& planPath) {
    const auto plan = mgl::parseText(fileText(planPath)).document;
    CHECK(plan);
    const auto song = mgl::compile(*plan, {});
    CHECK(song.ok());
    std::string openText;
    for (const int state : {0, 1, 2, 3}) {  // no mark, a mark here, a mark only on another branch, marks that can't be read
        Composition c = *song.composition;
        PrivateMark mark;
        mark.id = "pm1";
        if (state == 1) CHECK(setPrivateMarks(c, {mark}).ok());
        if (state == 3) c.metadata[kPrivateMarksKey] = "unreadable";
        MemoryWorkspaceStore store;
        auto s = WorkspaceService::create(store, "Yard");
        CHECK(s.ok());
        auto head = s->snapshot("main");
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head->token.str();
        r.proposed = compiledEnvelope(head->envelope, *plan, c).value();
        r.reason = "test";
        CHECK(s->commit(r, Actor::user()).ok());
        const std::string main = s->snapshot("main")->branch.id.str();
        if (state == 2) {
            CHECK(s->createBranch("other", BranchKind::Alternative, s->snapshot("main")->revision.id.str(), Actor::user()).ok());
            head = s->snapshot("other");
            r.branch = "other";
            r.baseToken = head->token.str();
            r.proposed = head->envelope;
            CHECK(setPrivateMarks(r.proposed.score, {mark}).ok());
            CHECK(s->commit(r, Actor::user()).ok());
        }
        album::Album a;
        for (const char* id : {"first", "second"}) {
            album::Track t;
            t.id = id;
            t.title = id;
            t.branch = main;
            a.tracks.push_back(t);
        }
        AlbumService albums(s.value());
        const auto inputs = albums.exportInputs(a);
        CHECK(inputs.ok());
        const auto files = album::exportBundle(a, "1", inputs.value(), album::ArcReport{});
        CHECK(files.ok());
        int plans = 0;
        for (const auto& f : files.value()) {
            if (!f.name.ends_with(".mgl")) continue;
            ++plans;
            CHECK(isPrivateText(f.bytes) == (state != 0));  // the file tool server hides exactly the files with the line (private.route.r12_files)
            if (state == 0) openText = f.bytes;
            CHECK(withoutPrivateLine(f.bytes) == openText);
        }
        CHECK(plans == 2);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(private_export_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    const int rc = which == "text" && argc > 3 ? exportedText(argv[2], argv[3]) : which == "import" && argc > 2 ? importFile(argv[2])
                   : which == "album" && argc > 2 ? albumFiles(argv[2]) : 2;
    if (rc == 0) std::printf("private_export_check %s: OK\n", which.c_str());
    return rc;
}
