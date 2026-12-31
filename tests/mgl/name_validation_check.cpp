// MG-1970: mgl.name_validation (specs/1970-mg-1970-mgl-plan-and-diagnostics-system-guard-part-2-of--part-4). An invisible
// code point in the title and a reserved entry name are warnings when a plan is read (mgl::checkPlan) and are refused by
// the workspace plan commit (ws::compilePlan, ws.plan.name) before anything is written, unless the song's plan already
// has them. Planted plans in tests/fixtures/mgl/mg1970; in-memory workspace only. Qt-free, offline.
// The plans of the version corpus are read too: which of them have such a name (corpusCases).
//   name_validation_check <tests/fixtures/mgl/mg1970> <tests/r6/mgl/versions-v3>
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/name_rules.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

std::string fx;

std::string readText(const std::string& name, const std::string& folder = fx) {
    std::ifstream in(folder + "/" + name, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

mgl::Document parse(const std::string& text) {
    auto p = mgl::parseAny(text);
    check(p.ok(), "parses: " + text.substr(0, 60));
    return p.ok() ? *p.document : mgl::Document{};
}

std::vector<const mgl::Diagnostic*> withCode(const mgl::PlanCheck& c, const std::string& code) {
    std::vector<const mgl::Diagnostic*> out;
    for (const auto& d : c.diagnostics)
        if (d.code == code) out.push_back(&d);
    return out;
}

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

// Commits `text` on a fresh song after `first` (when not empty); returns the result of the second commit.
struct Committed {
    bool ok = false;
    std::string code, message;
    bool unchanged = false;  // the refused commit wrote nothing and the head token stayed
};
Committed commit(const std::string& first, const std::string& text) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "names", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    if (!first.empty()) check(ws::compilePlan(person, {first, 1, person.token(), "first"}).ok(), "the first plan commits");
    const std::string token = person.token();
    const std::size_t before = events(store);
    auto r = ws::compilePlan(person, {text, 1, person.token(), "second"});
    Committed c;
    c.ok = r.ok();
    if (!r.ok()) {
        c.code = r.error().code;
        c.message = r.error().message;
    }
    c.unchanged = events(store) == before && person.token() == token;
    return c;
}

void titleCases() {
    const std::string zwsp = readText("zwsp_title.mgl");
    {
        const auto c = commit("", zwsp);
        check(!c.ok && c.code == "ws.plan.name", "zwsp_title is refused with ws.plan.name: " + c.code + " " + c.message);
        check(c.message.find("U+200B ZERO WIDTH SPACE at column 6") != std::string::npos, "the refusal names U+200B and the column: " + c.message);
        check(c.unchanged, "a refused commit writes nothing");
    }
    {
        const auto pc = mgl::checkPlan(zwsp);
        const auto w = withCode(pc, mgl::kNameInvisibleCode);
        check(pc.ok() && w.size() == 1 && w[0]->severity == mgl::Severity::Warning, "checkPlan: one warning, plan still ok");
        check(!w.empty() && !w[0]->fixes.empty(), "the warning offers a fix");
        if (!w.empty() && !w[0]->fixes.empty()) {
            auto fixed = mgl::applyFix(zwsp, w[0]->fixes[0]);
            check(fixed.ok() && fixed.value().find("\"NightDrive\"") != std::string::npos, "the fix deletes the code point");
            if (fixed.ok()) check(withCode(mgl::checkPlan(fixed.value()), mgl::kNameInvisibleCode).empty(), "the fixed plan has no finding");
        }
    }
    {
        const auto f = mgl::nameFindings(parse(readText("only_invisible_title.mgl")));
        check(f.size() == 1 && f[0].codePoints.size() == 1 && f[0].codePoints[0].firstColumn == 1 && f[0].codePoints[0].count == 3,
              "only_invisible_title: the first code point and the count");
        check(!f.empty() && f[0].message.find("(3 times)") != std::string::npos, "the message says how many: " + (f.empty() ? "" : f[0].message));
    }
    {
        const auto f = mgl::nameFindings(parse(readText("mixed_title.mgl")));
        check(f.size() == 2 && f[0].codePoints[0].value == 0x200E && f[1].codePoints[0].value == 0xFEFF, "mixed_title: one finding per code point");
        check(f.size() == 2 && f[0].codePoints[0].name == "LEFT-TO-RIGHT MARK" && f[1].codePoints[0].name == "ZERO WIDTH NO-BREAK SPACE", "names from the table");
    }
    {  // The parent already has the same title: the old song stays editable.
        const mgl::Document doc = parse(zwsp);
        check(mgl::nameFindings(doc, &doc).empty(), "an identical parent title is no finding");
        mgl::Document other = doc;
        other.title = "Other";
        check(mgl::nameFindings(doc, &other).size() == 1, "a different parent title is still a finding");
    }
    check(mgl::codePointName(0xFE03) == "VARIATION SELECTOR-4" && mgl::codePointName(0xE0041) == "TAG A" && mgl::codePointName(0x0001) == "CONTROL",
          "range names");
    check(!mgl::isInvisibleCodePoint(0x0009) && !mgl::isInvisibleCodePoint(0x000A) && mgl::isInvisibleCodePoint(0xE007F), "tab and line feed are not listed");
}

void nameCases() {
    const std::string reserved = readText("reserved_track.mgl");
    const auto p = mgl::parseAny(reserved);
    if (p.ok()) {
        const auto c = commit("", reserved);
        check(!c.ok && c.code == "ws.plan.name" && c.message.find("track name SECTION is a reserved MGL word") != std::string::npos,
              "reserved_track is refused by name: " + c.message);
        check(c.unchanged, "nothing changes");
        check(mgl::nameFindings(*p.document, &*p.document).empty(), "a parent with track SECTION keeps it editable");
    } else {
        // The text form cannot spell a keyword as a name; the JSON form below can.
        check(withCode(mgl::checkPlan(reserved), mgl::kNameReservedCode).empty(), "reserved_track does not load as text");
    }
    check(mgl::nameFindings(parse(readText("lower_words.mgl"))).empty(), "lower_words: rhythm, key and note are free names");
    check(commit("", readText("lower_words.mgl")).ok, "lower_words commits");

    // JSON form: every entry kind, with the id: prefix and a keyword.
    const mgl::Document clean = parse(readText("clean.mgl"));
    struct Planted { const char* kind; std::string name; };
    for (const Planted& k : {Planted{"track", "id:3"}, Planted{"section", "SECTION"}, Planted{"theme", "THEME"}, Planted{"phrase", "PHRASE"},
                             Planted{"harmony", "HARMONY"}}) {
        mgl::Document d = clean;
        const std::string kind = k.kind;
        if (kind == "track") d.tracks[0].name = k.name;
        if (kind == "section") d.sections[0].name = k.name;
        if (kind == "theme") {
            mgl::ThemeStmt t;
            t.name = k.name;
            d.themes.push_back(t);
        }
        if (kind == "phrase") {
            mgl::PhraseStmt ph;
            ph.name = k.name;
            d.phrases.push_back(ph);
        }
        if (kind == "harmony") d.harmonies[0].name = k.name;
        const auto f = mgl::nameFindings(d);
        check(f.size() == 1 && f[0].kind == kind && f[0].code == mgl::kNameReservedCode, std::string("planted ") + kind + " " + k.name);
        check(mgl::nameFindings(d, &d).empty(), std::string("parent keeps ") + kind);
    }
    // A name starting with id: is already refused by the identifier rule of the JSON form (mgl.schema.identifier), so the
    // commit stops earlier, naming it; nameFindings still names it (planted above).
    const auto c = commit("", readText("reserved_json.json"));
    check(!c.ok && c.message.find("id:3") != std::string::npos, "reserved_json refuses id:3: " + c.code + " " + c.message);
    const auto k = commit("", readText("reserved_keyword.json"));
    check(!k.ok && k.code == "ws.plan.name" && k.message.find("track name PHRASE") != std::string::npos, "a JSON keyword name is refused: " + k.message);
    check(k.unchanged, "nothing changes (JSON)");
    check(commit("", readText("clean.mgl")).ok, "a clean plan commits");
}

// Every plan of the version corpus that loads as it stands (T011): no invisible code point in a title, no reserved name but the section
// THEME of one plan that the corpus holds in both forms. A new corpus plan with a finding is named here.
void corpusCases(const std::string& corpus) {
    const auto manifest = Json::parse(readText("manifest.json", corpus));
    check(manifest.ok(), "the corpus manifest is read");
    if (!manifest.ok()) return;
    std::size_t loaded = 0;
    std::vector<std::string> found;
    for (const Json& e : manifest.value()["entries"].asArray()) {
        // Only a plan that loads as it stands: a round 1 plan is migrated first, a later version's plan is refused.
        if (e["expect"]["outcome"].asString() != "accepted") continue;
        ++loaded;
        for (const auto& f : mgl::nameFindings(parse(readText(e["file"].asString(), corpus)))) found.push_back(e["id"].asString() + ": " + f.message);
    }
    check(loaded >= 25, "plans of the corpus that load: " + std::to_string(loaded));
    for (const auto& f : found) {
        std::printf("corpus %s\n", f.c_str());
        check(f == "r1-reference-plan-loose: section name THEME is a reserved MGL word" ||
                  f == "r1-json-reference-plan: section name THEME is a reserved MGL word", "an expected finding: " + f);
    }
    check(found.size() == 2, "findings in the corpus: " + std::to_string(found.size()));
}
}  // namespace

MG_TEST_MAIN_ARGS(name_validation_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: name_validation_check <tests/fixtures/mgl/mg1970> <tests/r6/mgl/versions-v3>\n");
        return 2;
    }
    fx = argv[1];
    titleCases();
    nameCases();
    corpusCases(argv[2]);
    if (failures) return 1;
    std::printf("name_validation_check: OK\n");
    return 0;
}
