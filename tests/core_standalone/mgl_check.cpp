// Qt-free MGL check (MG-147+): links only mg_core and runs in the core-only preset, proving the MGL module
// keeps the MG-009 boundary. Each MGL feature appends a smoke step here.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/coverage.h"
#include "midigenesis/mgl/robustness.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/schema.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/exit_codes.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/patch.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/timeline.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
const char* kReference = R"({"mgl_version":1,"title":"Original Study","tempos":[{"bpm":128}],
 "key":{"tonic":"D","mode":"minor"},"meters":[{"numerator":4,"denominator":4}],
 "sections":[{"name":"INTRO","bars":16},{"name":"THEME","bars":32}],
 "harmonies":[{"name":"main","bars":[["Dm"],["Bb"],["F"],["C"]]}],
 "themes":[{"name":"MAIN","motif":["D5","F5","A5","G5"],"rhythm":["1/4","1/8","1/8","1/2"],"development":"sequential"}],
 "tracks":[{"name":"BASS","engine":"bass_octave","follow":{"kind":"harmony","target":"main"},"register":{"low":"D2","high":"D3"}},
           {"name":"LEAD","engine":"contour_arch","theme":"MAIN","variation":0.35}]})";
}  // namespace

MG_TEST_MAIN(mgl_core_check) {
    // MG-147: strict versioned JSON AST, canonical dump, refusal of unknown fields.
    auto r = mg::mgl::loadJson(kReference);
    CHECK(r.ok());
    const std::string canon = mg::mgl::dumpCanonical(*r.document);
    auto again = mg::mgl::loadJson(canon);
    CHECK(again.ok());
    CHECK(mg::mgl::dumpCanonical(*again.document) == canon);
    auto bad = mg::mgl::loadJson(R"({"mgl_version":1,"tracks":[{"name":"A","notes":[]}]})");
    CHECK(!bad.ok());
    CHECK(mg::mgl::countCode(bad.diagnostics, "mgl.schema.unknown_field") == 1);

    // MG-148: lexer tokenizes the reference text plan and refuses shell syntax with a located diagnostic.
    auto lexed = mg::mgl::lex("MGL 1\nCOMPOSITION \"Original Study\"\nTEMPO 128\nTRACK BASS { ENGINE bass_octave; REGISTER D2..D3 }\n");
    CHECK(lexed.ok());
    CHECK(lexed.tokens.size() == 18);
    auto shell = mg::mgl::lex("ENGINE $(rm)");
    CHECK(!shell.ok());
    CHECK(shell.diagnostics[0].code == "mgl.lex.unexpected_char" && shell.diagnostics[0].location.column == 8);

    // MG-149: the text form of the reference plan parses to the same canonical AST as its JSON form.
    auto parsed = mg::mgl::parseText(
        "MGL 1\nCOMPOSITION \"Original Study\"\nTEMPO 128\nKEY D_MINOR\nMETER 4/4\nSECTION INTRO 16 BARS\nSECTION THEME 32 BARS\n"
        "HARMONY { Dm | Bb | F | C }\nTHEME MAIN { MOTIF D5 F5 A5 G5; RHYTHM 1/4 1/8 1/8 1/2; DEVELOPMENT SEQUENTIAL }\n"
        "TRACK BASS { ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }\nTRACK LEAD { ENGINE contour_arch; THEME MAIN; VARIATION 0.35 }\n");
    CHECK(parsed.ok());
    CHECK(mg::mgl::sameAst(*parsed.document, *r.document));
    CHECK(!mg::mgl::parseText("MGL 1\nHARMONY { [[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[ C ]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]] }").ok());

    // MG-150: the reference plan resolves against the built-in registry; unknown engines and cycles are refused.
    CHECK(mg::mgl::validateSemantics(*parsed.document).ok());
    auto badEngine = mg::mgl::parseText("MGL 1\nTRACK A { ENGINE no_such_engine; FOLLOW TRACK B }\nTRACK B { FOLLOW TRACK A }");
    CHECK(badEngine.ok());
    auto sem = mg::mgl::validateSemantics(*badEngine.document);
    CHECK(mg::mgl::countCode(sem.diagnostics, "mgl.sem.unknown_engine") == 1);
    CHECK(mg::mgl::countCode(sem.diagnostics, "mgl.sem.cycle") == 1);

    // MG-151: a pickup plan yields an exact timeline whose canonical TimeMap agrees bar by bar; off-grid rhythm refused.
    auto timed = mg::mgl::parseText("MGL 1\nPICKUP 1/4\nMETER 3/4\nMETER 7/8 AT BAR 3\nTEMPO 100 AT BAR 2 BEAT 5/2\n");
    CHECK(timed.ok());
    auto tl = mg::mgl::buildTimeline(*timed.document);
    CHECK(tl.ok());
    const mg::TimeMap tm = tl.timeline->timeMap();
    CHECK(tm.validate().ok());
    for (int bar = 0; bar <= 8; ++bar) {
        const mg::Tick start = bar == 0 ? 0 : tl.timeline->barStart(bar).value();
        CHECK(tm.barToTick(tl.timeline->scoreBar(bar)) == start);
    }
    CHECK(tl.timeline->positionToTick({2, mg::Rational(5, 2)}).value() == 480 + 1440 + 720);
    auto offGrid = mg::mgl::parseText("MGL 1\nPPQ 96\nTHEME T { MOTIF C4; RHYTHM 1/8t5 }\n");
    CHECK(offGrid.ok());
    CHECK(!mg::mgl::buildTimeline(*offGrid.document).ok());

    // MG-152: roman/absolute harmony with a lock over mixed meter; transposition keeps spans and locks; a locked chord
    // in the score is never overwritten.
    auto harm = mg::mgl::parseText("MGL 1\nKEY D_MINOR\nMETER 4/4\nMETER 7/8 AT BAR 2\nSECTION A 3 BARS\n"
                                   "HARMONY { i | Bb V7 | i ; LOCK BARS 2..2; CADENCE AUTHENTIC }\n");
    CHECK(harm.ok());
    CHECK(mg::mgl::validateSemantics(*harm.document).ok());
    auto htl = mg::mgl::buildTimeline(*harm.document);
    CHECK(htl.ok());
    auto real = mg::mgl::realizeHarmony(*harm.document, *htl.timeline);
    CHECK(real.ok() && real.spans.size() == 4);
    CHECK(real.spans[1].start == 1920 && real.spans[2].end == 1920 + 1680 && real.spans[1].locked && real.spans[2].symbol == "A7");
    auto up = mg::mgl::transposeHarmony(*harm.document, 3);
    CHECK(up.ok());
    auto upReal = mg::mgl::realizeHarmony(up.value(), *htl.timeline);
    CHECK(upReal.ok() && upReal.spans[2].symbol == "C7" && upReal.spans[1].locked && upReal.spans[1].start == 1920);
    mg::Composition comp;
    CHECK(mg::mgl::applyHarmony(comp, mg::mgl::toChordEvents(real)).ok());
    CHECK(!mg::mgl::applyHarmony(comp, mg::mgl::toChordEvents(upReal)).ok());
    CHECK(comp.chords[1].symbol == "Bb");

    // MG-153: interval and pitch forms share one stable identity; exact transforms; phrase recurrences; cycles refused.
    auto mot = mg::mgl::parseText("MGL 1\nTHEME MAIN { MOTIF D5 F5 R A5; RHYTHM 1/4 1/8 1/8 1/2 }\n"
                                  "THEME IV { INTERVALS D5 3 R 4; RHYTHM 1/4 1/8 1/8 1/2 }\n"
                                  "THEME ANSWER FROM MAIN { TRANSFORM INVERT D5; TRANSFORM AUGMENT 3/2 }\n"
                                  "PHRASE P { MAIN; REST 1/4; MAIN TRANSPOSE 5 }\n");
    CHECK(mot.ok());
    CHECK(mg::mgl::validateSemantics(*mot.document).ok());
    auto res = mg::mgl::resolveMotifs(*mot.document);
    CHECK(res.ok());
    CHECK(res.motifs.at("MAIN").identity == "mot1-58dbf5b11b642303" && res.motifs.at("IV").identity == res.motifs.at("MAIN").identity);
    CHECK(*res.motifs.at("ANSWER").notes[3].pitch == 67 && res.motifs.at("ANSWER").notes[3].length == mg::Rational(3, 4));
    CHECK(res.phrases.at("P").recurrences.size() == 2 && res.phrases.at("P").recurrences[1].offset == mg::Rational(5, 4));
    auto cyc = mg::mgl::parseText("MGL 1\nPHRASE A { B }\nPHRASE B { A }\n");
    CHECK(cyc.ok());
    CHECK(mg::mgl::countCode(mg::mgl::resolveMotifs(*cyc.document).diagnostics, "mgl.motif.cycle") == 1);

    // MG-154: a three-role arrangement with an override and an energy ramp compiles with exact boundaries and a
    // note-free skeleton; overrides for inactive sections are refused.
    auto arr = mg::mgl::parseText("MGL 1\nTEMPO 120\nSECTION A 4 BARS { ENERGY 0.2 TO 0.8 }\nSECTION B 6 BARS\n"
                                  "TRACK D { ROLE drums; ENGINE drums_rock; DENSITY 0.5; IN B { DENSITY 0.9 } }\n"
                                  "TRACK L { ROLE lead; ENGINE contour_arch; INSTRUMENT synth_lead; SECTIONS B }\nTRACK P { INSTRUMENT synth_pad }\n");
    CHECK(arr.ok());
    CHECK(mg::mgl::validateSemantics(*arr.document).ok());
    auto atl = mg::mgl::buildTimeline(*arr.document);
    CHECK(atl.ok());
    auto compiled = mg::mgl::compileArrangement(*arr.document, *atl.timeline);
    CHECK(compiled.ok() && compiled.arrangement->endTick == 10 * 1920 && compiled.arrangement->sections[1].startTick == 4 * 1920);
    CHECK(compiled.arrangement->cells.size() == 2 + 1 + 2 && *compiled.arrangement->cell("D", "B")->density == 0.9);
    CHECK(compiled.arrangement->tracks[0].channel == 10 && compiled.arrangement->tracks[1].channel == 1 && compiled.arrangement->tracks[2].role == mg::TrackRole::Pad);
    CHECK(*compiled.arrangement->energyAtBar(4) == 0.8);
    const mg::Composition skel = mg::mgl::arrangementSkeleton(*compiled.arrangement, *arr.document, *atl.timeline);
    CHECK(skel.tracks.size() == 3 && skel.sections.size() == 2 && skel.tracks[1].notes.empty());
    auto inactive = mg::mgl::parseText("MGL 1\nSECTION A 4 BARS\nSECTION B 4 BARS\nTRACK T { SECTIONS A; IN B { MUTE } }\n");
    CHECK(inactive.ok());
    CHECK(mg::mgl::countCode(mg::mgl::validateSemantics(*inactive.document).diagnostics, "mgl.arr.inactive_section") == 1);

    // MG-155: an exact-note patch changes only its region, and a patch touching a locked note changes nothing.
    {
        mg::Composition score;
        score.timeMap = mg::TimeMap(480);
        mg::Track t;
        t.id = score.allocateId();
        t.name = "LEAD";
        for (int i = 0; i < 8; ++i) {
            mg::Note n;
            n.id = score.allocateId();
            n.start = 1920 * i;
            n.duration = 960;
            n.pitch = 60 + i;
            n.locked = i == 6;
            t.notes.push_back(n);
        }
        score.tracks.push_back(t);
        auto pdoc = mg::mgl::parseText("MGL 1\nPATCH TRACK LEAD BARS 3..4 { CLEAR; NOTE D5 AT BAR 3 BEAT 2 LENGTH 1/8 VELOCITY 99; CC 64 = 127 AT BAR 4 }\n");
        CHECK(pdoc.ok());
        CHECK(mg::mgl::validateSemantics(*pdoc.document).ok());
        auto ptl = mg::mgl::buildTimeline(*pdoc.document);
        CHECK(ptl.ok());
        const mg::Composition before = score;
        auto pr = mg::mgl::applyPatches(score, *pdoc.document, *ptl.timeline);
        CHECK(pr.ok && pr.report.notesRemoved == 2 && pr.report.notesAdded == 1 && pr.report.controlsAdded == 1);
        CHECK(score.tracks[0].notes.size() == 7 && score.tracks[0].notes[0] == before.tracks[0].notes[0] &&
              score.tracks[0].notes[5] == before.tracks[0].notes[6] && score.tracks[0].notes[6] == before.tracks[0].notes[7]);
        auto locked = mg::mgl::parseText("MGL 1\nPATCH TRACK LEAD BAR 7 { VELOCITY 1 }\n");
        CHECK(locked.ok());
        const mg::Composition beforeLock = score;
        auto lr = mg::mgl::applyPatches(score, *locked.document, *ptl.timeline);
        CHECK(!lr.ok && mg::mgl::countCode(lr.diagnostics, "mgl.patch.locked_note") == 1);
        CHECK(mg::toJson(score) == mg::toJson(beforeLock));
    }

    // MG-156: the reference plan formats canonically and parses back to the same AST; a legacy round-1 plan
    // migrates to MGL 1; a newer version is refused.
    {
        auto canonical = mg::mgl::formatText(*r.document);
        CHECK(canonical.ok());
        auto reparsed = mg::mgl::parseText(*canonical.text);
        CHECK(reparsed.ok() && mg::mgl::sameAst(*reparsed.document, *r.document));
        CHECK(mg::mgl::formatText(*reparsed.document).text == canonical.text);
        auto legacy = mg::Json::parse(R"({"title":"L","genre":"pop","tempo":100,"key":{"tonic":7,"scale":"major"},"meter":[4,4],
            "sections":[{"label":"a","type":"verse","bars":4,"energy":0.5,"harmony":"I IV V I"}],"tracks":[{"role":"bass","engine":"bass_octave"}]})");
        CHECK(legacy.ok());
        auto migrated = mg::mgl::migrateJson(legacy.value());
        CHECK(migrated.ok() && migrated.fromVersion == 0);
        auto loaded = mg::mgl::fromJson(*migrated.json);
        CHECK(loaded.ok() && loaded.document->key->tonic == "G" && loaded.document->harmonies.size() == 1);
        auto newer = mg::mgl::migrateJson(mg::Json::parse(R"({"mgl_version":2})").value());
        CHECK(!newer.ok() && mg::mgl::countCode(newer.diagnostics, "mgl.migrate.newer_version") == 1);
        // docs/lab/macos.md MAC-TEST-028: a legacy meter or bar count that MGL text cannot carry is refused with
        // mgl.migrate.invalid_legacy (before: cast and printed as text that does not parse again).
        for (const char* legacyCase : {R"("meter":[-1,4],"sections":[{"label":"a","bars":4}])", R"("meter":[0,4],"sections":[{"label":"a","bars":4}])",
                                R"("meter":[4,3],"sections":[{"label":"a","bars":4}])", R"("meter":[4,0],"sections":[{"label":"a","bars":4}])",
                                R"("meter":[4,4],"sections":[{"label":"chorus","bars":4294967296}])",
                                R"("meter":[4,4],"sections":[{"label":"chorus","bars":-2}])"}) {
            auto j = mg::Json::parse(std::string(R"({"title":"L","genre":"pop","tempo":100,"key":{"tonic":0,"scale":"major"},)") + legacyCase +
                                     R"(,"tracks":[{"role":"bass","engine":"bass_octave"}]})");
            CHECK(j.ok());
            auto m = mg::mgl::migrateJson(j.value());
            CHECK(!m.ok() && mg::mgl::countCode(m.diagnostics, "mgl.migrate.invalid_legacy") == 1);
        }
        auto edge = mg::mgl::migrateJson(
            mg::Json::parse(R"({"title":"L","genre":"pop","tempo":100,"key":{"tonic":0,"scale":"major"},"meter":[7,8],
                "sections":[{"label":"a","type":"verse","bars":2147483647}],"tracks":[{"role":"bass","engine":"bass_octave"}]})").value());
        CHECK(edge.ok());
    }

    // MG-157: a generator-free plan compiles to exact notes; an engine plan compiles to identical MIDI per seed.
    {
        auto ex = mg::mgl::parseText("MGL 1\nPPQ 96\nMETER 4/4\nSECTION A 1 BARS\nTHEME T { MOTIF C5 E5; RHYTHM 1/4 1/4 }\nTRACK M { ROLE lead; THEME T }\n");
        CHECK(ex.ok());
        auto cr = mg::mgl::compile(*ex.document);
        CHECK(cr.ok() && cr.composition->tracks.size() == 1 && cr.composition->tracks[0].notes.size() == 4);
        CHECK(cr.composition->tracks[0].notes[3].start == 288 && cr.composition->tracks[0].notes[3].pitch == 76);
        mg::mgl::CompileOptions o;
        o.seed = 2026;
        auto a = mg::mgl::compile(*parsed.document, o);
        auto b = mg::mgl::compile(*parsed.document, o);
        CHECK(a.ok() && b.ok());
        CHECK(mg::midi::writeSmf(mg::midi::compositionToSmf(*a.composition)) == mg::midi::writeSmf(mg::midi::compositionToSmf(*b.composition)));
        CHECK(a.sourceMap.forNote(a.composition->tracks[0].notes[0].id) != nullptr);
    }

    // MG-158: a compiled plan decompiles to exact-note directives that compile back to the same supported events.
    {
        mg::mgl::CompileOptions o;
        o.seed = 7;
        auto first = mg::mgl::compile(*parsed.document, o);
        CHECK(first.ok());
        auto dec = mg::mgl::decompile(*first.composition);
        CHECK(dec.ok() && !dec.document->patches.empty());
        auto recompiled = mg::mgl::compile(*dec.document);
        CHECK(recompiled.ok());
        CHECK(mg::mgl::roundtripProjection(*recompiled.composition) == mg::mgl::roundtripProjection(*first.composition));
        auto badMidi = mg::mgl::decompileMidi(std::vector<std::uint8_t>{1, 2, 3});
        CHECK(!badMidi.ok() && mg::mgl::countCode(badMidi.diagnostics, "mgl.decompile.midi") == 1);
    }

    // MG-159: a transaction applies atomically against its base revision and undoes exactly; a stale one is refused.
    {
        mg::mgl::CompileOptions o;
        o.seed = 5;
        auto txBase = mg::mgl::compile(*parsed.document, o);
        CHECK(txBase.ok());
        mg::mgl::Project project{*parsed.document, *txBase.composition};
        const std::string rev0 = mg::mgl::revisionOf(project);
        mg::mgl::TxOp adjustOp;
        adjustOp.kind = mg::mgl::TxOpKind::AdjustTrack;
        adjustOp.track = "BASS";
        adjustOp.program = 34;
        mg::mgl::TxOp regen;
        regen.kind = mg::mgl::TxOpKind::RegeneratePhrase;
        regen.track = "LEAD";
        regen.section = "THEME";
        regen.seed = 9;
        auto receipt = mg::mgl::applyTransaction(project, mg::mgl::Transaction{rev0, {adjustOp, regen}});
        CHECK(receipt.ok && project.score.tracks[0].program == 34 && mg::mgl::revisionOf(project) != rev0);
        auto stale = mg::mgl::applyTransaction(project, mg::mgl::Transaction{rev0, {adjustOp}});
        CHECK(!stale.ok && mg::mgl::countCode(stale.diagnostics, "mgl.tx.stale_revision") == 1);
        auto undone = mg::mgl::undoTransaction(project, receipt);
        CHECK(undone.ok && mg::mgl::revisionOf(project) == rev0);
    }

    // MG-160: previews estimate without generating and leave their inputs untouched; a dry run agrees with the apply.
    {
        const std::string planBefore = mg::mgl::dumpCanonical(*parsed.document);
        auto pv = mg::mgl::previewCompile(*parsed.document);
        CHECK(pv.ok && pv.estimate.bars == 48 && pv.estimate.engineCells == 4 && pv.estimate.chords == 48);
        CHECK(pv.estimate.engineNoteUpperBound == 32u * 4u * 48u * 2u);
        CHECK(mg::mgl::dumpCanonical(*parsed.document) == planBefore);
        mg::mgl::CompileOptions o;
        o.seed = 5;
        auto pvBase = mg::mgl::compile(*parsed.document, o);
        CHECK(pvBase.ok());
        const mg::mgl::Project project{*parsed.document, *pvBase.composition};
        const std::string scoreBefore = mg::toJson(project.score).dump();
        mg::mgl::TxOp regenOp;
        regenOp.kind = mg::mgl::TxOpKind::RegeneratePhrase;
        regenOp.track = "LEAD";
        regenOp.section = "THEME";
        regenOp.seed = 9;
        auto dry = mg::mgl::previewTransaction(project, mg::mgl::Transaction{mg::mgl::revisionOf(project), {regenOp}});
        CHECK(dry.ok && dry.changes.size() == 1 && dry.changes[0].kind == "regenerate");
        CHECK(mg::toJson(project.score).dump() == scoreBefore);
    }

    // MG-161: CLI exit codes are classified in core: parse 4, validation/refusal 5, generation 6, none 0.
    {
        auto badText = mg::mgl::parseText("MGL 1\nTRACK A { ENGINE \n");
        CHECK(!badText.ok() && mg::mgl::cliExitCode(badText.diagnostics) == mg::mgl::CliExit::Parse);
        auto semantic = mg::mgl::compile(*mg::mgl::parseText("MGL 1\nSECTION S 1 BARS\nTRACK A { ENGINE nope }\n").document);
        CHECK(!semantic.ok() && mg::mgl::cliExitCode(semantic.diagnostics) == mg::mgl::CliExit::Validation);
        CHECK(mg::mgl::exitClassOf("mgl.compile.engine_failed") == mg::mgl::CliExit::Generation);
        CHECK(mg::mgl::exitClassOf("mgl.tx.stale_revision") == mg::mgl::CliExit::Validation);
        CHECK(mg::mgl::cliExitCode({}) == mg::mgl::CliExit::Ok);
    }

    // MG-162: editor language services are Qt-free: lexer highlighting, completion on incomplete text, the CLI check pipeline.
    {
        auto h = mg::mgl::highlightLine("TRACK A { ENGINE x } // c");
        CHECK(!h.spans.empty() && h.spans.front().kind == mg::mgl::HighlightKind::Keyword && h.spans.back().kind == mg::mgl::HighlightKind::Comment);
        const std::string partial = "MGL 1\nSECTION INTRO 2 BARS\nTRACK A { SECTIONS IN";
        auto c = mg::mgl::completeAt(partial, partial.size());
        CHECK(c.context == "section" && c.items.size() == 1 && c.items[0].text == "INTRO");
        auto chk = mg::mgl::checkPlan("MGL 1\nSECTION S 1 BARS\nTRACK A { ENGINE nope }\n");
        CHECK(!chk.ok() && mg::mgl::countCode(chk.diagnostics, "mgl.sem.unknown_engine") == 1);
        mg::Composition emptyComp;
        CHECK(!mg::mgl::compositionHasLocks(emptyComp));
    }

    // MG-163: the JSON schema is pinned and accepts a valid plan; model examples compile.
    {
        CHECK(mg::sha256Hex(mg::mgl::mglSchemaText()) == mg::mgl::kMglSchemaSha256);
        CHECK(mg::mgl::validateJsonSchema(mg::mgl::mglJsonSchema(), mg::Json::parse(kReference).value()).empty());
        CHECK(!mg::mgl::validateJsonSchema(mg::mgl::mglJsonSchema(), mg::Json::parse("{\"mgl_version\":1,\"x\":1}").value()).empty());
        CHECK(mg::mgl::modelExamples().size() >= 8);
        auto ex = mg::mgl::parseText(mg::mgl::modelExamples().front().text);
        CHECK(ex.ok() && mg::mgl::compile(*ex.document).ok());
        CHECK(mg::sha256Hex(mg::mgl::modelReference()) == mg::mgl::kModelReferenceSha256);
        // Paper/code mismatch item 23: the quick reference states BPM, CLEAR, LOCK and TENSION as docs/mgl/grammar.md does.
        const std::string ref = mg::mgl::modelReference();
        for (const char* needle : {"`TEMPO 96 BPM`", "CLEAR [NOTES|CONTROLS|ALL]", "`LOCK BARS a..b`", "TENSION t", "tension.curve_correlation"})
            CHECK(ref.find(needle) != std::string::npos);
    }

    // MG-164: >= 100 counted constructs; a track plays a phrase; DENSITY 0 silences an engine cell.
    {
        CHECK(mg::mgl::countedConstructs() >= mg::mgl::kMinCoveredConstructs);
        auto ph = mg::mgl::parseText("MGL 1\nSECTION S 1 BARS\nTHEME M { MOTIF C5 }\nPHRASE P { M; REST 1/4 }\nTRACK T { ROLE LEAD; THEME P }\n");
        CHECK(ph.ok());
        auto phc = mg::mgl::compile(*ph.document);
        CHECK(phc.ok() && phc.composition->tracks.at(0).notes.size() == 2);
        auto dn = mg::mgl::parseText("MGL 1\nSECTION S 1 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS; DENSITY 0 }\n");
        CHECK(dn.ok());
        auto dnc = mg::mgl::compile(*dn.document);
        CHECK(dnc.ok() && dnc.composition->tracks.at(0).notes.empty());
    }

    // MG-165: a corpus exercise (inlined copy of exercises/ex08_phrase_track.mgl) validates and compiles deterministically.
    {
        const char* ex = "MGL 1\nCOMPOSITION \"Phrase on a track\"\nKEY E_MINOR\nTEMPO 110\nSECTION A 4 BARS\n"
                         "THEME CELL { INTERVALS E4 3 2 -2; RHYTHM 1/8 1/8 1/8 1/8 }\n"
                         "PHRASE TUNE { CELL; CELL TRANSPOSE 5; REST 1/2; CELL TRANSPOSE 7 RETROGRADE }\nTRACK LEAD { ROLE LEAD; THEME TUNE }\n";
        auto p = mg::mgl::parseText(ex);
        CHECK(p.ok());
        auto a = mg::mgl::compile(*p.document), b = mg::mgl::compile(*p.document);
        CHECK(a.ok() && b.ok());
        CHECK(mg::midi::writeSmf(mg::midi::compositionToSmf(*a.composition)) == mg::midi::writeSmf(mg::midi::compositionToSmf(*b.composition)));
    }

    // MG-166: adversarial plans and a short seeded campaign fail bounded in the core-only build; diagnostics are sanitized.
    {
        mg::mgl::FuzzOptions fo;
        fo.iterations = 40;
        fo.caseSeconds = 60.0;
        mg::mgl::FuzzReport fr;
        std::size_t i = 0;
        for (const auto& c : mg::mgl::adversarialCases()) mg::mgl::checkInput(c.text, fo, i++, fr);
        CHECK(fr.ok());
        auto campaign = mg::mgl::fuzzInputs({std::string(kReference), "MGL 1\nSECTION S 2 BARS\nTRACK T { ENGINE bass_octave; ROLE BASS }\n"}, fo);
        CHECK(campaign.ok() && campaign.cases == 40);
        CHECK(mg::mgl::sanitizeText("a\x1b[31m\x01", 64) == "a\\x1b[31m\\x01");
    }

    // MG-615: a played THEME is a project motif, its notes are tagged and theme recurrence measures it (Qt-free core).
    {
        const char* tp = "MGL 1\nSECTION A 2 BARS\nSECTION B 2 BARS\nHARMONY { C | F | G | C }\n"
                         "THEME MAIN { MOTIF C5 E5 G5 E5; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK LEAD { ROLE LEAD; THEME MAIN }\n"
                         "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\n";
        auto tpp = mg::mgl::parseText(tp);
        CHECK(tpp.ok());
        auto tr = mg::mgl::compile(*tpp.document);
        CHECK(tr.ok());
        CHECK(tr.composition->motifs.size() == 1 && tr.composition->motifs[0].id == "MAIN");
        std::size_t tagged = 0;
        for (const auto& t : tr.composition->tracks)
            for (const auto& n : t.notes) {
                if (t.name == "LEAD") CHECK(n.motifId == "MAIN");
                else CHECK(n.motifId.empty());
                tagged += n.motifId.empty() ? 0 : 1;
            }
        CHECK(tagged == 16);
        auto trm = mg::analysis::findMetric(mg::analysis::computeMetrics(*tr.composition), "longform.theme_recurrence");
        CHECK(trm && !trm->unknown && trm->value == 1.0);
    }

    // MG-617: IN <SECTION> { THEME } on one track; the whole-song melody (all Lead tracks merged) follows a chorus edit.
    {
        std::string sp = "MGL 1\nSECTION VERSE 2 BARS\nSECTION CHORUS 2 BARS\nHARMONY { C | F | G | C }\n"
                         "THEME V { MOTIF C5 D5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }\nTHEME H { MOTIF G5 E5 C5 A5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                         "TRACK VOX { ROLE LEAD; THEME V; IN CHORUS { THEME H } }\n";
        auto spp = mg::mgl::parseText(sp);
        CHECK(spp.ok() && spp.document->tracks[0].overrides[0].theme == std::optional<std::string>("H"));
        auto fmt = mg::mgl::formatText(*spp.document);
        CHECK(fmt.ok() && fmt.text->find("IN CHORUS { THEME H }") != std::string::npos);
        auto sr = mg::mgl::compile(*spp.document);
        CHECK(sr.ok());
        std::size_t hookNotes = 0;
        for (const auto& n : sr.composition->tracks[0].notes) hookNotes += n.motifId == "H" ? 1 : 0;
        CHECK(hookNotes == 8);
        const auto src = mg::analysis::melodySource(*sr.composition);
        CHECK(src.kind == mg::analysis::MelodySourceKind::Lead && src.tracks.size() == 1);
        auto before = mg::analysis::findMetric(mg::analysis::computeMetrics(*sr.composition), "melody.range_usage");
        sp.replace(sp.find("G5 E5 C5 A5"), 11, "C5 C6 C5 C6");
        auto sr2 = mg::mgl::compile(*mg::mgl::parseText(sp).document);
        CHECK(sr2.ok());
        auto after = mg::analysis::findMetric(mg::analysis::computeMetrics(*sr2.composition), "melody.range_usage");
        CHECK(before && after && !before->unknown && !after->unknown && after->value > before->value + 0.02);
    }

    std::puts("mgl_check: OK (MGL linked without Qt)");
    return 0;
}
