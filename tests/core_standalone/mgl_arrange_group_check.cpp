// MG-3756, MG-3758, MG-3759, MG-3760, MG-3761 Qt-free checks: ARRANGE ENERGY and the contrast readout, a transactional fill,
// ENDING HIT and FADE, KEY_CHANGE FOLLOW and KEEP, and MGL skeletons from arrangement templates. Planted plans only.
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/contrast.h"
#include "midigenesis/mgl/fill.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/scaffold.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/transaction.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

constexpr Tick kBar = 4 * 480;

std::optional<mgl::Document> parse(const std::string& text) {
    auto p = mgl::parseText(text);
    for (const auto& d : p.diagnostics)
        if (d.severity == mgl::Severity::Error) std::fprintf(stderr, "parse: %s %s\n", d.code.c_str(), d.message.c_str());
    return p.document;
}

std::optional<Composition> build(const std::string& text, std::uint64_t seed = 1, std::vector<mgl::Diagnostic>* ds = nullptr) {
    auto doc = parse(text);
    if (!doc) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = seed;
    auto r = mgl::compile(*doc, o);
    for (const auto& d : r.diagnostics)
        if (d.severity == mgl::Severity::Error) std::fprintf(stderr, "compile: %s %s\n", d.code.c_str(), d.message.c_str());
    if (ds) *ds = r.diagnostics;
    return r.composition;
}

const Track* trackOf(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

std::vector<Note> notesIn(const Track& t, Tick from, Tick to) {
    std::vector<Note> out;
    for (const auto& n : t.notes)
        if (n.start >= from && n.start < to) out.push_back(n);
    return out;
}

bool hasCode(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    return std::any_of(ds.begin(), ds.end(), [&](const mgl::Diagnostic& d) { return d.code == code; });
}

std::vector<std::string> semanticCodes(const std::string& text) {
    std::vector<std::string> out;
    auto doc = parse(text);
    if (!doc) return {"parse"};
    for (const auto& d : mgl::validateSemantics(*doc).diagnostics)
        if (d.severity == mgl::Severity::Error) out.push_back(d.code);
    return out;
}

// MG-3756 ------------------------------------------------------------------------------------------------------------

const std::string kEnergyBody =
    "KEY C_MAJOR\nTEMPO 100\n"
    "SECTION LOW 4 BARS { ENERGY 0.2 }\nSECTION HIGH 4 BARS { ENERGY 0.8 }\n"
    "HARMONY main { I | IV | V | I }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS }\n"
    "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C6 }\n"
    "TRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n";

int energyRestThinDouble() {
    std::vector<mgl::Diagnostic> ds;
    auto on = build("MGL 1\nARRANGE ENERGY\n" + kEnergyBody, 1, &ds);
    auto off = build("MGL 1\n" + kEnergyBody);
    CHECK(on && off);
    CHECK(hasCode(ds, "mgl.compile.energy_arranged"));
    const Tick mid = 4 * kBar, end = 8 * kBar;
    // active roles: the pad rests in the quiet section only
    CHECK(notesIn(*trackOf(*on, "PAD"), 0, mid).empty());
    CHECK(!notesIn(*trackOf(*on, "PAD"), mid, end).empty());
    CHECK(!notesIn(*trackOf(*off, "PAD"), 0, mid).empty());
    // density: the keys keep fewer notes in the quiet section; the loud section adds octave doublings
    const auto onsets = [](const std::vector<Note>& ns) {
        std::set<Tick> s;
        for (const auto& n : ns) s.insert(n.start);
        return s.size();
    };
    CHECK(onsets(notesIn(*trackOf(*on, "KEYS"), 0, mid)) < onsets(notesIn(*trackOf(*off, "KEYS"), 0, mid)));
    CHECK(onsets(notesIn(*trackOf(*on, "BASS"), 0, mid)) < onsets(notesIn(*trackOf(*off, "BASS"), 0, mid)));
    CHECK(notesIn(*trackOf(*on, "KEYS"), mid, end).size() > notesIn(*trackOf(*off, "KEYS"), mid, end).size());
    // drums are neither thinned nor doubled; the bass is not doubled
    CHECK(notesIn(*trackOf(*on, "DRUMS"), mid, end).size() == notesIn(*trackOf(*off, "DRUMS"), mid, end).size());
    CHECK(notesIn(*trackOf(*on, "BASS"), mid, end).size() == notesIn(*trackOf(*off, "BASS"), mid, end).size());
    // PARAM energy_entry: a lead with entry 0.9 rests even in the loud section
    auto lead = build("MGL 1\nARRANGE ENERGY\n" + kEnergyBody + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; PARAM energy_entry = 0.9 }\n");
    CHECK(lead && trackOf(*lead, "LEAD")->notes.empty());
    CHECK(semanticCodes("MGL 1\n" + kEnergyBody + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; PARAM energy_entry = 1.5 }\n") ==
          std::vector<std::string>{"mgl.sem.param_range"});
    std::printf("mgl_arrange_group_check energy: OK\n");
    return 0;
}

int energyOffUnchanged() {
    // Without ARRANGE ENERGY the energy_entry parameter changes no note (it never reaches the engine) and the pad plays everywhere.
    auto plain = build("MGL 1\n" + kEnergyBody);
    auto withParam = build("MGL 1\n" + kEnergyBody.substr(0, kEnergyBody.size() - 2) + "; PARAM energy_entry = 0.9 }\n");
    CHECK(plain && withParam);
    for (std::size_t i = 0; i < plain->tracks.size(); ++i) CHECK(plain->tracks[i].notes == withParam->tracks[i].notes);
    // ARRANGE ENERGY is kept by the canonical text and the JSON form
    auto doc = parse("MGL 1\nARRANGE ENERGY\n" + kEnergyBody);
    CHECK(doc && doc->arrangeEnergy);
    auto text = mgl::formatText(*doc);
    CHECK(text.ok() && text.text->find("ARRANGE ENERGY\n") != std::string::npos);
    CHECK(mgl::toJson(*doc).dump().find("\"arrange\":\"energy\"") != std::string::npos);
    auto again = mgl::loadJson(mgl::toJson(*doc).dump());
    CHECK(again.document && again.document->arrangeEnergy);
    std::printf("mgl_arrange_group_check energy_off: OK\n");
    return 0;
}

int contrastPairs() {
    auto doc = parse("MGL 1\nARRANGE ENERGY\n" + kEnergyBody + "SECTION LOW2 2 BARS { ENERGY 0.2 }\n");
    CHECK(doc);
    const auto r = mgl::sectionContrast(*doc, 1);
    CHECK(r.ok && r.pairs.size() == 2);
    CHECK(r.pairs[0].from.name == "LOW" && r.pairs[0].to.name == "HIGH" && r.pairs[1].from.name == "HIGH" && r.pairs[1].to.name == "LOW2");
    CHECK(r.pairs[0].from.playing < r.pairs[0].to.playing);
    CHECK(!r.pairs[0].belowIntent);
    const std::string text = mgl::contrastText(r);
    CHECK(text.find("pair LOW -> HIGH energy 0.20 -> 0.80 playing 3 -> 4\n") != std::string::npos);
    CHECK(text.find("  PAD onsets/beat 0.00 -> ") != std::string::npos);
    const Json j = mgl::contrastJson(r);
    CHECK(j["pairs"].asArray().size() == 2 && j["pairs"].asArray()[0]["from"]["name"].asString() == "LOW");
    CHECK(mgl::contrastJson(mgl::sectionContrast(*doc, 1)).dump() == j.dump());  // deterministic
    std::printf("mgl_arrange_group_check contrast: OK\n");
    return 0;
}

// MG-3758 ------------------------------------------------------------------------------------------------------------

const std::string kFillPlan =
    "MGL 1\nKEY C_MAJOR\nSECTION VERSE 8 BARS\nSECTION CHORUS 4 BARS\nHARMONY main { I | IV | V | I }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK BASS { ENGINE bass_root_fifth; ROLE BASS }\n";

std::optional<mgl::Project> fillProject() {
    auto doc = parse(kFillPlan);
    if (!doc) return std::nullopt;
    auto r = mgl::compile(*doc);
    if (!r.ok()) return std::nullopt;
    return mgl::Project{*doc, *r.composition};
}

int fillKeepsGroove() {
    auto p = fillProject();
    CHECK(p);
    const mgl::Project before = *p;
    mgl::FillRequest req;
    req.track = "DRUMS";
    req.beforeSection = "CHORUS";
    req.seed = 7;
    auto plan = mgl::planFill(*p, req);
    CHECK(plan.ok() && plan.value().fromBar == 8 && plan.value().toBar == 8);
    auto receipt = mgl::applyTransaction(*p, plan.value().transaction);
    CHECK(receipt.ok);
    const Track& was = *trackOf(before.score, "DRUMS");
    const Track& now = *trackOf(p->score, "DRUMS");
    CHECK(notesIn(was, 0, 7 * kBar) == notesIn(now, 0, 7 * kBar));          // bars 1-7 byte-identical
    CHECK(notesIn(was, 8 * kBar, 12 * kBar) == notesIn(now, 8 * kBar, 12 * kBar));
    CHECK(notesIn(was, 7 * kBar, 8 * kBar) != notesIn(now, 7 * kBar, 8 * kBar));  // the fill bar changed
    CHECK(trackOf(before.score, "BASS")->notes == trackOf(p->score, "BASS")->notes);
    CHECK(p->plan.tracks[0].engine == before.plan.tracks[0].engine);  // the engine is set back
    // refusals that need no score
    req.beforeSection = "VERSE";
    CHECK(!mgl::planFill(before, req).ok() && mgl::planFill(before, req).error().code == "mgl.fill.no_bar_before");
    req.beforeSection = "BRIDGE";
    CHECK(mgl::planFill(before, req).error().code == "mgl.fill.unknown_section");
    req.beforeSection = "CHORUS";
    req.bars = 5;
    CHECK(mgl::planFill(before, req).error().code == "mgl.fill.bars");
    req.bars = 2;
    CHECK(mgl::planFill(before, req).ok() && mgl::planFill(before, req).value().fromBar == 7);
    std::printf("mgl_arrange_group_check fill: OK\n");
    return 0;
}

int fillLockRefused() {
    auto p = fillProject();
    CHECK(p);
    for (auto& t : p->score.tracks)
        if (t.name == "DRUMS")
            for (auto& n : t.notes)
                if (n.start >= 7 * kBar && n.start < 8 * kBar) { n.locked = true; break; }
    mgl::FillRequest req;
    req.track = "DRUMS";
    req.beforeSection = "CHORUS";
    auto plan = mgl::planFill(*p, req);
    CHECK(!plan.ok() && plan.error().code == "mgl.fill.locked" && plan.error().message.find("bar 8") != std::string::npos);
    // a locked track is refused by the transaction, all or nothing
    auto q = fillProject();
    CHECK(q);
    for (auto& t : q->score.tracks)
        if (t.name == "DRUMS") t.locked = true;
    const std::string rev = mgl::revisionOf(*q);
    auto plan2 = mgl::planFill(*q, req);
    CHECK(plan2.ok());
    auto receipt = mgl::applyTransaction(*q, plan2.value().transaction);
    CHECK(!receipt.ok && mgl::revisionOf(*q) == rev);
    // a locked section over the window (VERSE holds bar 8) is refused too, all or nothing
    auto r = fillProject();
    CHECK(r);
    CHECK(!r->score.sections.empty());
    r->score.sections.front().locked = true;  // VERSE, the first section
    const std::string rev3 = mgl::revisionOf(*r);
    auto plan3 = mgl::planFill(*r, req);
    const bool refused3 = !plan3.ok() || !mgl::applyTransaction(*r, plan3.value().transaction).ok;
    CHECK(refused3 && mgl::revisionOf(*r) == rev3);
    std::printf("mgl_arrange_group_check fill_lock: OK\n");
    return 0;
}

int fillUndo() {
    auto p = fillProject();
    CHECK(p);
    const std::string rev = mgl::revisionOf(*p);
    const mgl::Project before = *p;
    mgl::FillRequest req;
    req.track = "DRUMS";
    req.beforeSection = "CHORUS";
    auto plan = mgl::planFill(*p, req);
    CHECK(plan.ok());
    auto receipt = mgl::applyTransaction(*p, plan.value().transaction);
    CHECK(receipt.ok && mgl::revisionOf(*p) != rev);
    auto undone = mgl::undoTransaction(*p, receipt);
    CHECK(undone.ok && mgl::revisionOf(*p) == rev && toJson(p->score).dump() == toJson(before.score).dump());
    std::printf("mgl_arrange_group_check fill_undo: OK\n");
    return 0;
}

// MG-3759 ------------------------------------------------------------------------------------------------------------

std::string endingPlan(const std::string& ending) {
    return "MGL 1\nKEY C_MAJOR\nSECTION A 2 BARS\nSECTION B 2 BARS" + ending + "\nHARMONY main { I | IV | V | I }\n"
           "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK BASS { ENGINE bass_root_fifth; ROLE BASS }\n"
           "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C6 }\n";
}

int endingHit() {
    std::vector<mgl::Diagnostic> ds;
    auto c = build(endingPlan(" { ENDING HIT AT BEAT 3 }"), 1, &ds);
    auto plain = build(endingPlan(""));
    CHECK(c && plain && hasCode(ds, "mgl.compile.ending"));
    const Tick hit = 3 * kBar + 2 * 480, end = 4 * kBar;
    for (const auto& t : c->tracks) {
        const Track& was = *trackOf(*plain, t.name);
        const auto before = notesIn(t, 0, 3 * kBar), plainBefore = notesIn(was, 0, 3 * kBar);
        CHECK(before.size() == plainBefore.size());  // the bars before the last bar are unchanged (ids may be renumbered)
        for (std::size_t k = 0; k < before.size(); ++k)
            CHECK(before[k].start == plainBefore[k].start && before[k].pitch == plainBefore[k].pitch && before[k].duration == plainBefore[k].duration &&
                  before[k].velocity == plainBefore[k].velocity);
        for (const auto& n : t.notes) {
            CHECK(n.end() <= end);
            CHECK(n.start < hit ? n.end() <= hit : n.start == hit && n.end() == end);
        }
    }
    const auto at = [&](const std::string& name) { return notesIn(*trackOf(*c, name), hit, end); };
    std::vector<int> drums;
    for (const auto& n : at("DRUMS")) drums.push_back(n.pitch);
    std::sort(drums.begin(), drums.end());
    CHECK((drums == std::vector<int>{36, 49}));
    CHECK(at("BASS").size() == 1 && at("BASS")[0].pitch % 12 == 5);  // the root of F: section B starts the harmony again, bar 4 is IV
    std::vector<int> keys;
    for (const auto& n : at("KEYS")) keys.push_back(n.pitch % 12);
    std::sort(keys.begin(), keys.end());
    CHECK((keys == std::vector<int>{0, 5, 9}));  // F major
    std::printf("mgl_arrange_group_check ending_hit: OK\n");
    return 0;
}

int endingFade() {
    auto c = build(endingPlan(" { ENDING FADE 2 BARS }"));
    auto plain = build(endingPlan(""));
    CHECK(c && plain);
    for (std::size_t i = 0; i < c->tracks.size(); ++i) {
        const auto& now = c->tracks[i].notes;
        const auto& was = plain->tracks[i].notes;
        CHECK(now.size() == was.size());
        for (std::size_t k = 0; k < now.size(); ++k) {
            CHECK(now[k].start == was[k].start && now[k].pitch == was[k].pitch && now[k].duration == was[k].duration);
            if (now[k].start < 2 * kBar) CHECK(now[k].velocity == was[k].velocity);
            else CHECK(now[k].velocity <= was[k].velocity);
        }
        CHECK(now.back().velocity < was.back().velocity);
    }
    std::printf("mgl_arrange_group_check ending_fade: OK\n");
    return 0;
}

int endingChecks() {
    CHECK(semanticCodes("MGL 1\nSECTION A 2 BARS { ENDING HIT }\nSECTION B 2 BARS\n") == std::vector<std::string>{"mgl.sem.ending_not_last"});
    CHECK(semanticCodes("MGL 1\nSECTION A 2 BARS { ENDING HIT AT BEAT 5 }\n") == std::vector<std::string>{"mgl.sem.range"});
    CHECK(semanticCodes("MGL 1\nSECTION A 2 BARS { ENDING FADE 3 BARS }\n") == std::vector<std::string>{"mgl.sem.range"});
    CHECK(semanticCodes("MGL 1\nSECTION A 2 BARS { ENDING FADE 1 BAR }\n").empty());
    // canonical text and JSON keep the ending
    for (const std::string item : {"ENDING HIT AT BEAT 3", "ENDING FADE 2 BARS", "ENDING HIT"}) {
        auto doc = parse("MGL 1\nSECTION A 2 BARS { " + item + " }\n");
        CHECK(doc);
        auto text = mgl::formatText(*doc);
        CHECK(text.ok() && text.text->find(item + " }") != std::string::npos);
        auto again = mgl::loadJson(mgl::toJson(*doc).dump());
        CHECK(again.document && mgl::toJson(*again.document).dump() == mgl::toJson(*doc).dump());
    }
    // a section named ENDING still parses (ENDING is not reserved)
    CHECK(parse("MGL 1\nSECTION ENDING 2 BARS\n"));
    std::printf("mgl_arrange_group_check ending_checks: OK\n");
    return 0;
}

// MG-3760 ------------------------------------------------------------------------------------------------------------

std::string keyPlan(const std::string& item, bool modulate = true) {
    return std::string("MGL 1\nKEY C_MAJOR\nSECTION A 2 BARS\nHARMONY main { I | I") + (modulate ? "; MODULATE D_MAJOR AT BAR 2" : "") +
           " }\nTHEME M { MOTIF C5 E5 G5 C6 }\nTRACK LEAD { ROLE LEAD; THEME M" + item + " }\n";
}

std::vector<int> pitches(const Composition& c, Tick from, Tick to) {
    std::vector<int> out;
    for (const auto& n : notesIn(c.tracks.at(0), from, to)) out.push_back(n.pitch);
    return out;
}

// The spec's planted case: E dorian, the second chorus in F# dorian, LEAD plays HOOK in both choruses.
std::string dorianPlan(const std::string& item) {
    return "MGL 1\nKEY E_DORIAN\nSECTION CHORUS1 1 BAR\nSECTION CHORUS2 1 BAR { HARMONY lift }\nHARMONY main { i }\n"
           "HARMONY lift { i; MODULATE F#_DORIAN AT BAR 1 }\nTHEME HOOK { MOTIF E5 G5 B5 E6 }\nTRACK LEAD { ROLE LEAD; THEME HOOK" + item + " }\n";
}

int keyDorianPlanted() {
    auto c = build(dorianPlan(""));
    CHECK(c);
    CHECK((pitches(*c, 0, kBar) == std::vector<int>{76, 79, 83, 88}));            // first chorus as written
    const auto moved = pitches(*c, kBar, 2 * kBar);
    CHECK((moved == std::vector<int>{78, 81, 85, 90}));                            // up 2 semitones
    const std::set<int> fSharpDorian = {6, 8, 9, 11, 1, 3, 4};
    for (int p : moved) CHECK(fSharpDorian.count(p % 12));
    auto kept = build(dorianPlan("; KEY_CHANGE KEEP"));
    CHECK(kept);
    CHECK((pitches(*kept, kBar, 2 * kBar) == std::vector<int>{76, 79, 83, 88}));
    auto doc = parse(dorianPlan("; KEY_CHANGE KEEP"));
    CHECK(doc);
    const auto report = mgl::lintPlan(*doc);
    std::vector<mgl::LintFinding> found;
    for (const auto& f : report.findings)
        if (f.rule == "lint.theme.key_mismatch") found.push_back(f);
    CHECK(found.size() == 1 && found[0].section == "CHORUS2" && found[0].theme == "HOOK" &&
          found[0].message.find("plays G, which is not in F# dorian") != std::string::npos);
    auto follow = parse(dorianPlan(""));
    CHECK(follow);
    const auto quiet = mgl::lintPlan(*follow);
    CHECK(std::none_of(quiet.findings.begin(), quiet.findings.end(), [](const mgl::LintFinding& x) { return x.rule == "lint.theme.key_mismatch"; }));
    std::printf("mgl_arrange_group_check key_dorian: OK\n");
    return 0;
}

int keyFollow() {
    auto c = build(keyPlan(""));
    CHECK(c);
    CHECK((pitches(*c, 0, kBar) == std::vector<int>{72, 76, 79, 84}));
    CHECK((pitches(*c, kBar, 2 * kBar) == std::vector<int>{74, 78, 81, 86}));  // a whole tone up, in D major
    auto explicitFollow = build(keyPlan("; KEY_CHANGE FOLLOW"));
    CHECK(explicitFollow && explicitFollow->tracks[0].notes == c->tracks[0].notes);
    std::printf("mgl_arrange_group_check key_follow: OK\n");
    return 0;
}

int keyKeepLint() {
    auto c = build(keyPlan("; KEY_CHANGE KEEP"));
    CHECK(c);
    CHECK((pitches(*c, kBar, 2 * kBar) == std::vector<int>{72, 76, 79, 84}));
    auto doc = parse(keyPlan("; KEY_CHANGE KEEP"));
    CHECK(doc);
    const auto report = mgl::lintPlan(*doc);
    const auto f = std::find_if(report.findings.begin(), report.findings.end(), [](const mgl::LintFinding& x) { return x.rule == "lint.theme.key_mismatch"; });
    CHECK(f != report.findings.end() && f->track == "LEAD" && f->message.find("plays C, which is not in D major") != std::string::npos);
    auto follow = parse(keyPlan(""));
    CHECK(follow);
    const auto quiet = mgl::lintPlan(*follow);
    CHECK(std::none_of(quiet.findings.begin(), quiet.findings.end(), [](const mgl::LintFinding& x) { return x.rule == "lint.theme.key_mismatch"; }));
    auto text = mgl::formatText(*doc);
    CHECK(text.ok() && text.text->find("KEY_CHANGE KEEP") != std::string::npos);
    CHECK(mgl::toJson(*doc).dump().find("\"key_change\":\"keep\"") != std::string::npos);
    std::printf("mgl_arrange_group_check key_keep: OK\n");
    return 0;
}

int keyNoModulation() {
    auto a = build(keyPlan("", false));
    auto b = build(keyPlan("; KEY_CHANGE KEEP", false));
    CHECK(a && b && a->tracks[0].notes == b->tracks[0].notes);
    CHECK((pitches(*a, kBar, 2 * kBar) == std::vector<int>{72, 76, 79, 84}));
    std::printf("mgl_arrange_group_check key_none: OK\n");
    return 0;
}

// MG-3761 ------------------------------------------------------------------------------------------------------------

std::string upper(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return s;
}

int scaffoldAllValidate() {
    std::size_t n = 0;
    for (const auto& t : gen::arrangementTemplates()) {
        mgl::ScaffoldOptions o;
        o.templateId = t.id;
        auto text = mgl::scaffoldText(o);
        if (!text.ok()) std::fprintf(stderr, "%s: %s\n", t.id.c_str(), text.error().message.c_str());
        CHECK(text.ok());
        auto doc = parse(text.value());
        CHECK(doc);
        const auto sem = mgl::validateSemantics(*doc);
        for (const auto& d : sem.diagnostics)
            if (d.severity == mgl::Severity::Error) std::fprintf(stderr, "%s: %s %s\n", t.id.c_str(), d.code.c_str(), d.message.c_str());
        CHECK(sem.ok());
        auto again = mgl::formatText(*doc);
        CHECK(again.ok() && *again.text == text.value());  // canonical
        ++n;
    }
    CHECK(n >= 8);
    mgl::ScaffoldOptions bad;
    bad.templateId = "no_such_form";
    CHECK(!mgl::scaffoldText(bad).ok() && mgl::scaffoldText(bad).error().code == "mgl.scaffold.unknown_template");
    bad.templateId = gen::arrangementTemplates().front().id;
    bad.key = "H_MAJOR";
    CHECK(!mgl::scaffoldText(bad).ok());
    std::printf("mgl_arrange_group_check scaffold_validate: OK\n");
    return 0;
}

int scaffoldCompilesInOrder() {
    for (const auto& t : gen::arrangementTemplates()) {
        mgl::ScaffoldOptions o;
        o.templateId = t.id;
        o.key = "D_MINOR";
        auto c = build(mgl::scaffoldText(o).value());
        if (!c) std::fprintf(stderr, "%s does not compile\n", t.id.c_str());
        CHECK(c && c->sections.size() == t.sections.size());
        for (std::size_t i = 0; i < t.sections.size(); ++i)
            CHECK(c->sections[i].label == upper(t.sections[i].label) && c->sections[i].bars == t.sections[i].bars);
    }
    // US1-2: the short verse-chorus form, typed here from the spec; the drums rest in the outro (its last 4 of 48 bars).
    mgl::ScaffoldOptions o;
    o.templateId = "song_verse_chorus_short";
    const auto song = build(mgl::scaffoldText(o).value());
    CHECK(song);
    const std::vector<std::pair<std::string, int>> want = {{"INTRO", 4}, {"VERSE1", 8}, {"CHORUS1", 8}, {"VERSE2", 8}, {"CHORUS2", 8}, {"CHORUS3", 8}, {"OUTRO", 4}};
    CHECK(song->sections.size() == want.size());
    for (std::size_t i = 0; i < want.size(); ++i) CHECK(song->sections[i].label == want[i].first && song->sections[i].bars == want[i].second);
    const Tick outro = song->timeMap.barToTick(44);
    std::size_t before = 0;
    for (const auto& t : song->tracks)
        if (t.role == TrackRole::Drums)
            for (const auto& n : t.notes) {
                CHECK(n.start < outro);
                ++before;
            }
    CHECK(before > 0);
    std::printf("mgl_arrange_group_check scaffold_compile: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_arrange_group_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "energy") return energyRestThinDouble();
    if (which == "energy_off") return energyOffUnchanged();
    if (which == "contrast") return contrastPairs();
    if (which == "fill") return fillKeepsGroove();
    if (which == "fill_lock") return fillLockRefused();
    if (which == "fill_undo") return fillUndo();
    if (which == "ending_hit") return endingHit();
    if (which == "ending_fade") return endingFade();
    if (which == "ending_checks") return endingChecks();
    if (which == "key_follow") return keyFollow();
    if (which == "key_keep") return keyKeepLint();
    if (which == "key_none") return keyNoModulation();
    if (which == "key_dorian") return keyDorianPlanted();
    if (which == "scaffold_validate") return scaffoldAllValidate();
    if (which == "scaffold_compile") return scaffoldCompilesInOrder();
    std::fprintf(stderr, "unknown case '%s'\n", which.c_str());
    return 2;
}
