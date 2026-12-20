// MG-1968: a song checked against the brief form: key, tempo and metre exactly, the section count in range and the
// length within tolerance (specs/1968-mg-1968-mgl-plan-and-diagnostics-system-guard-part-2-of--part-2). Planted songs only;
// Qt-free, offline. Fails when a wrong metre passes.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/analysis/brief_adherence.h"

using namespace mg;
using namespace mg::analysis;

#define BF_CHECK(x) do { if (!(x)) { std::printf("brief_form_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

// D minor, 96 BPM, 3/4, `sections` sections of 8 bars: 8 bars x 3 beats at 96 BPM = 15 s per section.
Composition song(int sections = 5, int numerator = 3, double bpm = 96.0, int tonic = 2, const char* scale = "minor") {
    Composition c;
    c.timeMap.setTempo(0, bpm);
    c.timeMap.setMeter(0, numerator, 4);
    c.key = KeySignature{tonic, scale};
    for (int i = 0; i < sections; ++i) {
        Section s;
        s.label = "S" + std::to_string(i + 1);
        s.startBar = i * 8;
        s.bars = 8;
        c.sections.push_back(s);
    }
    return c;
}

const BriefFormField* field(const BriefFormVerdict& v, const std::string& name) {
    for (const auto& f : v.fields)
        if (f.field == name) return &f;
    return nullptr;
}

Json parse(const std::string& text) { return Json::parse(text).value(); }

// Exactly `name` fails, every other stated field passes.
bool onlyFails(const BriefFormVerdict& v, const std::string& name) {
    if (v.status != "fail") return false;
    for (const auto& f : v.fields)
        if ((f.field == name) != (f.status == "fail")) return false;
    return true;
}

}  // namespace

MG_TEST_MAIN(brief_form_check) {
    auto form = briefFormFromJson(parse(R"({"schema": "mg.brief_form/1", "key": "D minor", "tempo": 96, "meter": "3/4",
                                            "sections": {"min": 4, "max": 6}, "length_seconds": 75})"));
    BF_CHECK(form.ok());
    const BriefForm& f = form.value();

    // A matching song passes on every field.
    const auto ok = checkBriefForm(f, song());
    BF_CHECK(ok.status == "pass" && ok.fields.size() == 5);
    for (const auto& x : ok.fields) BF_CHECK(x.status == "pass");
    BF_CHECK(field(ok, "length")->requested == "75 s +- 7.5" && field(ok, "length")->delivered == "75 s");
    BF_CHECK(field(ok, "key")->delivered == "D minor" && field(ok, "meter")->delivered == "3/4" && field(ok, "tempo")->delivered == "96");
    // Aeolian is minor.
    BF_CHECK(checkBriefForm(f, song(5, 3, 96.0, 2, "aeolian")).status == "pass");

    // A wrong metre fails (the test's fail case), at the opening and later in the song.
    const auto wrongMeter = checkBriefForm(f, song(5, 4));
    BF_CHECK(field(wrongMeter, "meter")->status == "fail" && field(wrongMeter, "meter")->delivered == "4/4");
    BF_CHECK(field(wrongMeter, "meter")->requested == "3/4" && wrongMeter.status == "fail");
    Composition later = song();
    later.timeMap.setMeter(16, 4, 4);
    const auto laterMeter = checkBriefForm(f, later);
    BF_CHECK(field(laterMeter, "meter")->status == "fail" && field(laterMeter, "meter")->delivered == "3/4, 4/4");

    // Every other one-field mismatch fails only that field.
    BF_CHECK(onlyFails(checkBriefForm(f, song(5, 3, 97.0)), "tempo"));
    BF_CHECK(onlyFails(checkBriefForm(f, song(5, 3, 96.0, 2, "major")), "key"));
    BF_CHECK(onlyFails(checkBriefForm(f, song(5, 3, 96.0, 5, "minor")), "key"));
    {
        BriefForm range = f;
        range.lengthSeconds.reset();
        BF_CHECK(onlyFails(checkBriefForm(range, song(3)), "sections"));
        BF_CHECK(onlyFails(checkBriefForm(range, song(7)), "sections"));
        BF_CHECK(checkBriefForm(range, song(4)).status == "pass" && checkBriefForm(range, song(6)).status == "pass");
    }
    {
        BriefForm len = f;
        len.sectionsMin.reset();
        len.sectionsMax.reset();
        len.lengthSeconds = 100.0;  // the song is 75 s: 25 s off, tolerance 10 s
        BF_CHECK(onlyFails(checkBriefForm(len, song()), "length"));
        len.lengthToleranceSeconds = 30.0;
        BF_CHECK(checkBriefForm(len, song()).status == "pass");
    }
    // A song without a declared key or tempo fails those fields.
    {
        Composition c = song();
        c.keyDeclared = false;
        c.tempoDeclared = false;
        const auto v = checkBriefForm(f, c);
        BF_CHECK(field(v, "key")->status == "fail" && field(v, "key")->delivered == "not declared");
        BF_CHECK(field(v, "tempo")->status == "fail" && field(v, "tempo")->delivered == "not declared");
    }
    // A later tempo change is counted, the opening tempo decides.
    {
        Composition c = song();
        c.timeMap.setTempo(c.timeMap.barToTick(16), 80.0);
        const auto v = checkBriefForm(f, c);
        BF_CHECK(field(v, "tempo")->status == "pass" && v.tempoChanges == 1);
    }

    // Unstated fields never fail.
    {
        auto onlyTempo = briefFormFromJson(parse(R"({"tempo": 96})"));
        BF_CHECK(onlyTempo.ok());
        const auto v = checkBriefForm(onlyTempo.value(), song(2, 4, 96.0, 7, "major"));
        BF_CHECK(v.status == "pass" && field(v, "tempo")->status == "pass");
        for (const char* name : {"key", "meter", "sections", "length"}) BF_CHECK(field(v, name)->status == "not_stated" && field(v, name)->requested.empty());
        const Json j = v.toJson();
        BF_CHECK(j["schema"].asString() == kBriefFormVerdictSchema && j["status"].asString() == "pass" && j["fields"].size() == 5);
    }

    // Refused brief forms.
    const auto code = [&](const std::string& text) {
        auto r = briefFormFromJson(parse(text));
        return r.ok() ? std::string("ok") : r.error().code;
    };
    BF_CHECK(code(R"({})") == "brief_form.empty");
    BF_CHECK(code(R"({"tempo": 96, "mood": "calm"})") == "brief_form.field");
    BF_CHECK(code(R"({"schema": "other/1", "tempo": 96})") == "brief_form.schema");
    BF_CHECK(code(R"({"tempo": "fast"})") == "brief_form.type");
    BF_CHECK(code(R"({"meter": "3/5"})") == "brief_form.value");
    BF_CHECK(code(R"({"key": "H minor"})") == "brief_form.value");
    BF_CHECK(code(R"({"sections": {"min": 6, "max": 4}})") == "brief_form.value");
    BF_CHECK(code(R"({"sections": {"few": 2}})") == "brief_form.field");
    BF_CHECK(code(R"({"length_seconds": -3})") == "brief_form.value");
    BF_CHECK(code(R"({"length_tolerance_seconds": 3, "tempo": 90})") == "brief_form.value");

    std::printf("brief_form_check: OK\n");
    return 0;
}
