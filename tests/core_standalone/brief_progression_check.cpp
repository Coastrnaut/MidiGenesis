// MG-2269: a brief's optional chord progression (brief field, per-bar comparison with the plan's chords) and the MG-1966
// declaration comparison before compile. Qt-free. Modes: field | progression | declarations.
// Prints "brief_progression_check: OK" when every case of the mode holds.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mgl/brief_progression.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

namespace {
using namespace mg::mgl;
namespace composer = mg::composer;

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::printf("FAIL %s\n", what.c_str());
    }
}

std::optional<Document> plan(const std::string& text) {
    auto r = parseAny(text);
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::printf("  %s\n", formatDiagnostic(d).c_str());
        return std::nullopt;
    }
    return *r.document;
}

std::string bMinor(const std::string& chords, const std::string& extra = {}) {
    return "MGL 1\nKEY B_MINOR\nTEMPO 100\n" + (extra.empty() ? "SECTION A 4 BARS { HARMONY h }\nHARMONY h { " + chords + " }\n" : extra) +
           "TRACK P { ENGINE pad_voice_led; ROLE PAD }\n";
}

std::vector<Diagnostic> compare(const std::string& text, std::optional<KeySpec> key, std::vector<std::string> progression) {
    auto d = plan(text);
    expect(d.has_value(), "the plan parses: " + text);
    if (!d) return {};
    return checkProgressionAgainstBrief(*d, key, progression);
}

std::string dump(const std::vector<Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += "\n  " + d.code + " " + d.path + ": " + d.message;
    return s;
}

void expectNotes(const std::string& name, const std::vector<Diagnostic>& ds, std::size_t n, const std::vector<std::string>& texts = {}) {
    expect(ds.size() == n, name + ": " + std::to_string(ds.size()) + " notes, want " + std::to_string(n) + dump(ds));
    for (const auto& d : ds) expect(d.severity == Severity::Note, name + ": every finding is a note" + dump(ds));
    for (const auto& t : texts)
        expect(std::any_of(ds.begin(), ds.end(), [&](const Diagnostic& d) { return d.message.find(t) != std::string::npos; }), name + ": a note says '" + t + "'" + dump(ds));
}

int field() {
    const std::string without = R"({"schema": "mg.composer.brief/1", "prompt": "a calm song", "tempo": 90, "instruments": [], "constraints": []})";
    auto a = composer::parseBrief(without);
    expect(a.ok(), "a brief without progression reads");
    if (!a.ok()) return 1;
    expect(a.value().progression.empty(), "no progression stated");
    expect(composer::canonicalBriefText(a.value()).find("progression") == std::string::npos, "the canonical text has no progression field");
    std::string with = without;
    with.insert(with.size() - 1, R"(, "progression": ["i", "VI", "III", "VII"])");
    auto b = composer::parseBrief(with);
    expect(b.ok(), "a brief with progression reads");
    if (!b.ok()) return 1;
    expect(b.value().progression == std::vector<std::string>{"i", "VI", "III", "VII"}, "the progression reads in order");
    auto again = composer::parseBrief(composer::canonicalBriefText(b.value()));
    expect(again.ok() && again.value() == b.value(), "the progression round-trips");
    expect(composer::briefHash(a.value()) != composer::briefHash(b.value()), "a stated progression is part of the hash");
    // MG-4498: a made-up access key typed as a chord is refused, in every message without repeating it.
    auto keyed = b.value();
    keyed.progression[1] = "sk-ant-fake0123456789";
    const std::string keyIssue = composer::briefKeyIssue(keyed);
    expect(!keyIssue.empty() && keyIssue.find("sk-ant") == std::string::npos, "a key typed as a chord is refused and not repeated");
    expect(composer::briefKeyIssue(b.value()).empty(), "chords are no key");
    bool named = false;
    for (const auto& i : composer::briefIssues(keyed)) named = named || (i.field == "progression" && i.message == keyIssue);
    expect(named, "the brief's own check names the same problem");
    // FR-007: the progression is never sent: the offline request and the plan brief read the same with and without it.
    composer::SongBrief same = b.value();
    same.progression.clear();
    expect(same == a.value(), "the brief without its progression equals the plain brief");
    expect(composer::toPlanBrief(a.value()) == composer::toPlanBrief(b.value()), "the plan brief is the same with and without progression");
    auto ra = composer::requestFromBrief(a.value(), 7), rb = composer::requestFromBrief(b.value(), 7);
    expect(ra.ok() && rb.ok() && mg::exporter::requestToJson(ra.value()).dump() == mg::exporter::requestToJson(rb.value()).dump(),
           "the offline song request is the same with and without progression");
    // Limits.
    std::string many = R"(, "progression": [)";
    for (int i = 0; i < 65; ++i) many += std::string(i ? ", " : "") + "\"I\"";
    many += "]";
    std::string tooMany = without;
    tooMany.insert(tooMany.size() - 1, many);
    auto c = composer::parseBrief(tooMany);
    expect(!c.ok() && c.error().code == "composer.brief.limit", "65 items are refused (composer.brief.limit)");
    std::string tooLong = without;
    tooLong.insert(tooLong.size() - 1, R"(, "progression": ["IIIIIIIIIIIIIIIII"])");
    auto e = composer::parseBrief(tooLong);
    expect(!e.ok() && e.error().code == "composer.brief.limit", "a 17-byte item is refused (composer.brief.limit)");
    std::string notText = without;
    notText.insert(notText.size() - 1, R"(, "progression": [5])");
    auto f = composer::parseBrief(notText);
    expect(!f.ok() && f.error().code == "composer.brief.field", "a non-text item is refused (composer.brief.field)");
    std::string empty = without;
    empty.insert(empty.size() - 1, R"(, "progression": ["i", ""])");
    auto g = composer::parseBrief(empty);
    expect(!g.ok() && g.error().code == "composer.brief.limit", "an empty item is refused (composer.brief.limit)");
    // A brief filled in by code is held to the same limits before it is used.
    const auto issue = [&](std::vector<std::string> chords) {
        composer::SongBrief x = a.value();
        x.progression = std::move(chords);
        for (const auto& i : composer::briefIssues(x))
            if (i.field == "progression") return i.code;
        return std::string();
    };
    expect(issue({"i", "VI"}).empty(), "a usable progression is no issue");
    expect(issue(std::vector<std::string>(65, "I")) == "composer.brief.progression", "65 chords are an issue");
    expect(issue({"i\n"}) == "composer.brief.progression", "a control character is an issue");
    return 0;
}

int progression() {
    const KeySpec bm{"B", "minor", {}};
    const std::vector<std::string> asked{"i", "VI", "III", "VII"};
    auto one = compare(bMinor("Bm | G | D | E"), bm, asked);
    expectNotes("b_minor", one, 1, {"bar 4: the brief asks for A (VII), the plan has E"});
    if (!one.empty()) expect(one[0].code == "mgl.sem.brief_progression_bar" && one[0].path == "/progression/3", "b_minor: code and path" + dump(one));
    expectNotes("match", compare(bMinor("Bm | G | D | A"), bm, asked), 0);
    expectNotes("inversion", compare(bMinor("Bm | G/B | D | A"), bm, asked), 0);
    expectNotes("extension", compare(bMinor("Bm | Gmaj7 | D | A"), bm, asked), 0);
    expectNotes("power", compare(bMinor("B5 | G | D | A"), bm, asked), 0);
    expectNotes("quality", compare(bMinor("B | G | D | A"), bm, asked), 1, {"bar 1: the brief asks for Bm (i), the plan has B"});
    auto none = compare(bMinor("Bm | G | D | A"), bm, {});
    expectNotes("no_progression", none, 1, {"progression not stated"});
    if (!none.empty()) expect(none[0].code == "mgl.sem.brief_no_progression", "no_progression: code" + dump(none));
    expectNotes("no_key", compare(bMinor("Bm | G | D | E"), std::nullopt, asked), 1, {"key not stated"});
    expectNotes("no_harmony", compare("MGL 1\nKEY B_MINOR\nSECTION A 4 BARS\nTRACK P { ENGINE pad_voice_led; ROLE PAD }\n", bm, asked), 1,
                {"the plan states no chords"});
    expectNotes("longer_than_song", compare(bMinor("Bm | G | D | A"), bm, std::vector<std::string>{"i", "VI", "III", "VII", "i", "VI"}), 1, {"bars 5 to 6", "not reached"});
    expectNotes("one_bar_longer", compare(bMinor("Bm | G | D | A"), bm, std::vector<std::string>{"i", "VI", "III", "VII", "i"}), 1, {"bar 5 of", "is not reached"});
    expectNotes("bad_roman", compare(bMinor("Bm | G | D | A"), bm, std::vector<std::string>{"i", "XQ", "III", "VII"}), 1, {"'XQ' is not a roman numeral"});
    const std::string two = "SECTION A 2 BARS { HARMONY h1 }\nSECTION B 2 BARS { HARMONY h2 }\nHARMONY h1 { Bm | G }\n";
    expectNotes("two_sections", compare(bMinor("", two + "HARMONY h2 { D | A }\n"), bm, asked), 0);
    expectNotes("two_sections_differ", compare(bMinor("", two + "HARMONY h2 { D | E }\n"), bm, asked), 1, {"bar 4:"});
    // A section without chords inside the song: its bars differ, and the bars after it are still compared.
    const std::string gap = "SECTION A 1 BARS { HARMONY h1 }\nSECTION B 1 BARS\nSECTION C 2 BARS { HARMONY h2 }\nHARMONY h1 { Bm }\n";
    expectNotes("gap", compare(bMinor("", gap + "HARMONY h2 { D | E }\n"), bm, asked), 2,
                {"bar 2: the brief asks for G (VI), the plan has no chord there", "bar 4: the brief asks for A (VII), the plan has E"});
    // The first chord of a bar counts, and the roman numerals of the plan language read as they do there.
    expectNotes("two_chords_in_a_bar", compare(bMinor("Bm | G A | D | A"), bm, asked), 0);
    expectNotes("borrowed", compare(bMinor("Bm | G | D | A"), KeySpec{"B", "major", {}}, std::vector<std::string>{"i", "bVI", "bIII", "bVII"}), 0);
    // Cap: 40 differing bars give 32 bar notes and one count note.
    std::string forty = "MGL 1\nKEY B_MINOR\nSECTION A 40 BARS { HARMONY h }\nHARMONY h { C }\nTRACK P { ENGINE pad_voice_led; ROLE PAD }\n";
    expectNotes("cap", compare(forty, bm, std::vector<std::string>(40, "i")), 33, {"8 more bars differ"});
    // The exit code is set by the program: cli.mgl_brief_progression_user_path checks it.
    return 0;
}

int declarations() {
    BriefValues brief;
    brief.key = KeySpec{"D", "minor", {}};
    brief.tempo = 90;
    brief.metre = std::pair<int, int>{3, 4};
    const auto codes = [](const std::vector<Diagnostic>& ds) {
        std::vector<std::string> c;
        for (const auto& d : ds)
            if (d.severity == Severity::Error) c.push_back(d.code);
        std::sort(c.begin(), c.end());
        return c;
    };
    const std::vector<std::string> want{"mgl.sem.brief_key_mismatch", "mgl.sem.brief_metre_mismatch", "mgl.sem.brief_tempo_mismatch"};
    auto d = plan("MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 2 BARS\nHARMONY main { C | G }\nTRACK P { ENGINE pad_voice_led; ROLE PAD }\n");
    if (d) expect(codes(checkPlanAgainstBrief(*d, brief)) == want, "three planted mismatches are reported");
    // A plan whose only error is a compile-stage one (eight tracks need more channels than TUNING leaves).
    std::string many = "MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nTUNING X 0 180 390 505 702 890 1090\nSECTION A 1 BARS\nHARMONY main { C }\n";
    for (int i = 0; i < 8; ++i) many += "TRACK P" + std::to_string(i) + " { ENGINE comp_block; ROLE CHORDS }\n";
    auto check = checkPlan(many);
    expect(check.document.has_value(), "the compile-fail plan reads and validates");
    expect(std::any_of(check.diagnostics.begin(), check.diagnostics.end(), [](const Diagnostic& x) { return x.code == "mgl.compile.tuning_channels"; }),
           "the compile-fail plan fails only at compile (mgl.compile.tuning_channels)");
    if (check.document) expect(codes(checkPlanAgainstBrief(*check.document, brief)) == want, "the three mismatches are reported on a plan that fails compile");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(brief_progression_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "field") rc = field();
    else if (mode == "progression") rc = progression();
    else if (mode == "declarations") rc = declarations();
    else std::printf("usage: brief_progression_check field|progression|declarations\n");
    if (rc != 0 || g_failures) {
        std::printf("brief_progression_check %s: %d failures\n", mode.c_str(), g_failures);
        return 1;
    }
    std::printf("brief_progression_check: OK\n");
    return 0;
}
