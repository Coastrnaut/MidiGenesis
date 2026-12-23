// MG-3329 (DRAFT-02a) Qt-free check of the brief read-back (midigenesis/ai/brief_readback.h).
//   brief_readback_check fields       AC-1 a word tempo with its span; AC-2 omitted fields are preset defaults; a tempo
//                                     word is inferred; no stated field without a span; the unresolved words
//   brief_readback_check edits        AC-3 one edit changes only its field (and the sections for a length edit)
//   brief_readback_check equivalent   AC-4 equivalent tempo phrasings read the same apart from the span
//   brief_readback_check nosend       AC-5 the read-back makes no provider contact
//   brief_readback_check tempo-line   MG-4284: the tempo of each kind of tempo word is a new song's, with the true reason
//   brief_readback_check planted-span | planted-edit   the planted faults (exit 1 is the expected result)
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <type_traits>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/brief_readback.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
const char* kFields[] = {"tempo", "key", "metre", "length", "sections", "instruments"};

// Planted faults: the read-back as the checks see it, with one fault put in.
enum class Plant { None, DropSpan, EditResetsTempo };
Plant gPlant = Plant::None;

mg::ai::BriefReadBack readBack(const std::string& prompt, const mg::ai::ReadBackEdits& e = {}) {
    auto r = mg::ai::briefReadBack(prompt, e, 1);
    check(r.ok(), "read-back of '" + prompt + "'");
    if (!r.ok()) return {};
    auto v = r.value();
    for (auto& f : v.fields) {
        if (gPlant == Plant::DropSpan && f.field == "tempo" && f.source == "stated") f.span.clear();
        if (gPlant == Plant::EditResetsTempo && f.field == "tempo" && (e.key || e.meter || e.bars)) { f.source = "default"; f.span.clear(); f.preset = v.preset; }
    }
    return v;
}
const mg::ai::ReadBackField* get(const mg::ai::BriefReadBack& r, const std::string& name) {
    for (const auto& f : r.fields)
        if (f.field == name) return &f;
    return nullptr;
}
void shape(const mg::ai::BriefReadBack& r, const std::string& what) {
    check(r.fields.size() == 6, what + ": six fields");
    for (std::size_t i = 0; i < r.fields.size() && i < 6; ++i) check(r.fields[i].field == kFields[i], what + ": field " + std::to_string(i) + " is " + kFields[i]);
    for (const auto& f : r.fields) {
        if (f.source == "stated" || f.source == "inferred") check(!f.span.empty(), what + ": " + f.field + " " + f.source + " has a span");
        if (f.source == "default") check(!f.preset.empty() && f.span.empty(), what + ": " + f.field + " default names the preset");
        check(f.source == "stated" || f.source == "inferred" || f.source == "default" || f.source == "edited", what + ": " + f.field + " source known");
    }
}
bool same(const mg::ai::ReadBackField& a, const mg::ai::ReadBackField& b, bool withSpan = true) {
    return a.field == b.field && a.value == b.value && a.source == b.source && a.preset == b.preset && (!withSpan || a.span == b.span);
}

int fieldsMode() {
    {  // AC-1
        const auto r = readBack("a lazy ninety beats a minute groove in D minor");
        shape(r, "AC-1");
        const auto* t = get(r, "tempo");
        check(t && t->value == "90 BPM" && t->source == "stated" && t->span == "ninety beats a minute", "AC-1 tempo 90 stated \"ninety beats a minute\" (got " + (t ? t->value + " " + t->source + " '" + t->span + "'" : "none") + ")");
        const auto* k = get(r, "key");
        check(k && k->value == "D minor" && k->source == "stated" && k->span == "in D minor", "AC-1 key D minor stated \"in D minor\"");
        bool lazy = false;
        for (const auto& w : r.unresolved) lazy = lazy || w == "lazy";
        check(lazy, "AC-1 'lazy' is listed as unresolved");
    }
    {  // AC-2
        const auto r = readBack("calm piano piece in D minor");
        shape(r, "AC-2");
        for (const char* f : {"metre", "length", "sections"}) {
            const auto* x = get(r, f);
            check(x && x->source == "default" && x->preset == r.preset, std::string("AC-2 ") + f + " is a default of preset " + r.preset + " (got " + (x ? x->source : "none") + ")");
        }
        const auto* k = get(r, "key");
        check(k && k->source == "stated", "AC-2 key stated");
    }
    {  // a tempo word is inferred, with the band's preset
        const auto r = readBack("a slow lofi hip hop beat");
        shape(r, "tempo word");
        const auto* t = get(r, "tempo");
        check(t && t->source == "inferred" && t->span == "slow" && t->preset == "lofi_hiphop", "tempo word inferred from 'slow', band of lofi_hiphop");
        const auto text = mg::ai::readBackText(r);
        check(text.find("(inferred from \"slow\", the 60-80 BPM range, preset lofi_hiphop)") != std::string::npos, "tempo word text line: " + text);
    }
    {  // stated metre, length and instruments; inferred sections
        const auto r = readBack("upbeat pop song in D minor at 3/4, 100 seconds with piano");
        shape(r, "all stated");
        const auto* m = get(r, "metre");
        check(m && m->value == "3/4" && m->source == "stated" && m->span == "3/4", "metre stated 3/4");
        const auto* l = get(r, "length");
        check(l && l->source == "stated" && l->span == "100 seconds", "length stated '100 seconds'");
        const auto* s = get(r, "sections");
        check(s && s->source == "inferred" && s->span == "100 seconds", "sections inferred from the length");
        const auto* i = get(r, "instruments");
        check(i && i->source == "stated" && i->span.find("piano") != std::string::npos, "instruments stated 'piano'");
    }
    {  // bare tonic: the mode is a default (MG-3381)
        const auto r = readBack("driving rock verse in E");
        const auto* k = get(r, "key");
        check(k && k->value == "E major (mode not stated, major by default)" && k->span == "in E", "bare tonic key read-back");
    }
    {  // nothing recognised: every field default
        const auto r = readBack("something nice");
        shape(r, "no field");
        for (const auto& f : r.fields) check(f.source == "default", "no field: " + f.field + " default");
    }
    {  // the JSON and text forms
        const auto r = readBack("a lazy ninety beats a minute groove in D minor");
        const auto j = mg::ai::readBackJson(r);
        check(j["schema"].asString() == "mg.brief_readback/1" && j["fields"].asArray().size() == 6, "json schema and fields");
        const auto text = mg::ai::readBackText(r);
        check(text.find("read-back tempo: 90 BPM (stated \"ninety beats a minute\")\n") != std::string::npos, "text tempo line: " + text);
    }
    return failures;
}

// MG-4284: the preview reads a tempo word as a new song does (MG-1405 ranges) and names the range, not an end of the band.
int tempoLineMode() {
    struct Case { const char* brief; const char* word; const char* range; };
    const Case cases[] = {{"slow trance", "slow", "60-80"}, {"fast lofi hip hop", "fast", "130-160"}, {"upbeat techno", "upbeat", "110-130"}, {"mid-tempo house", "mid-tempo", ""}};
    for (const auto& c : cases) {
        auto song = mg::ai::compilePrompt(c.brief);
        mg::ai::applyTempoWords(song, c.brief, mg::ai::TempoWordRoute::Ranges);  // as `generate --prompt` reads a new brief
        const auto r = readBack(c.brief);
        const auto* t = get(r, "tempo");
        const std::string bpm = song.tempo ? mg::ai::formatBpm(*song.tempo) + " BPM" : "none";
        check(t && t->value == bpm && t->source == "inferred" && t->span == c.word, std::string(c.brief) + ": the song has " + bpm + ", the preview " + (t ? t->value : "none"));
        const std::string range = c.range, preset = song.tempoResolution.wordPreset;
        const std::string want = "read-back tempo: " + bpm + " (inferred from \"" + c.word + "\", " +
                                 (range.empty() ? "default of preset " + preset : "the " + range + " BPM range, preset " + preset) + ")\n";
        const auto text = mg::ai::readBackText(r);
        check(text.find(want) != std::string::npos, std::string(c.brief) + ": wanted '" + want + "' in: " + text);
        const auto first = mg::ai::readBackJson(r)["fields"].asArray().at(0);
        check(first.asObject().size() == 5 && first["preset"].asString() == preset, std::string(c.brief) + ": the JSON field keeps its five members");
    }
    // A tempo in numbers beside a word wins, and so does an edited one.
    const auto stated = readBack("slow house at 124 bpm");
    const auto* s = get(stated, "tempo");
    check(s && s->value == "124 BPM" && s->source == "stated", "a tempo in numbers wins over the word");
    mg::ai::ReadBackEdits e;
    e.tempo = 90;
    const auto edited = readBack("slow trance", e);
    const auto* x = get(edited, "tempo");
    check(x && x->value == "90 BPM" && x->source == "edited", "an edited tempo wins over the word");
    return failures;
}

int editsMode() {
    const std::string brief = "calm piano piece in D minor at 70 bpm";  // a stated tempo, so the planted reset shows
    const auto base = readBack(brief);
    struct Case { const char* name; mg::ai::ReadBackEdits e; std::vector<std::string> changes; };
    mg::ai::ReadBackEdits key, tempo, meter, bars;
    key.key = mg::KeySignature{4, "minor"};
    tempo.tempo = 72;
    meter.meter = std::make_pair(3, 4);
    bars.bars = 24;
    const Case cases[] = {{"key", key, {"key"}}, {"tempo", tempo, {"tempo"}}, {"metre", meter, {"metre"}}, {"bars", bars, {"length", "sections"}}};
    for (const auto& c : cases) {
        const auto r = readBack(brief, c.e);
        shape(r, std::string("edit ") + c.name);
        for (std::size_t i = 0; i < r.fields.size() && i < base.fields.size(); ++i) {
            const bool expected = std::find(c.changes.begin(), c.changes.end(), r.fields[i].field) != c.changes.end();
            if (expected) check(!same(r.fields[i], base.fields[i]), std::string("edit ") + c.name + " changes " + r.fields[i].field);
            else check(same(r.fields[i], base.fields[i]), std::string("edit ") + c.name + " leaves " + r.fields[i].field + " unchanged (" + r.fields[i].value + " " + r.fields[i].source + ")");
        }
        const auto* first = get(r, c.changes.front());
        check(first && first->source == "edited", std::string("edit ") + c.name + ": source edited");
    }
    const auto keyed = readBack(brief, key);
    const auto* k = get(keyed, "key");
    check(k && k->value == "E minor", "key edit reads E minor");
    const auto barred = readBack(brief, bars);
    const auto* s = get(barred, "sections");
    int total = 0;
    if (s) {
        std::size_t p = 0;
        while ((p = s->value.find_first_of("0123456789", p)) != std::string::npos) {
            std::size_t q = s->value.find_first_not_of("0123456789", p);
            total += std::stoi(s->value.substr(p, q - p));
            p = q == std::string::npos ? s->value.size() : q;
        }
    }
    check(total == 24, "length edit: the sections add up to 24 bars (got " + std::to_string(total) + ")");
    return failures;
}

int equivalentMode() {
    const char* forms[] = {"house groove at ninety BPM", "house groove at 90 beats per minute", "house groove at ninety beats a minute", "house groove at 90 bpm"};
    const auto first = readBack(forms[0]);
    for (const char* f : forms) {
        const auto r = readBack(f);
        shape(r, f);
        for (std::size_t i = 0; i < r.fields.size() && i < first.fields.size(); ++i)
            check(same(r.fields[i], first.fields[i], false), std::string("'") + f + "' " + r.fields[i].field + " matches the first form");
        const auto* t = get(r, "tempo");
        check(t && t->value == "90 BPM" && t->source == "stated", std::string("'") + f + "' tempo 90 stated");
    }
    for (const char* f : {"ninety people dancing", "tempo of one song"}) {
        const auto none = readBack(f);
        const auto* t = get(none, "tempo");
        check(t && t->source == "default", std::string("'") + f + "' states no tempo");
    }
    // MG-4134 FR-001 changes one form on purpose: a new request reads the spoken "one-twenty bpm" as 120; the readings
    // before it keep "no tempo" for stored requests.
    {
        const auto spoken = readBack("a one-twenty bpm groove");
        const auto* t = get(spoken, "tempo");
        check(t && t->value == "120 BPM" && t->source == "stated", "'a one-twenty bpm groove' reads 120 in a new request (MG-4134)");
        check(mg::ai::statedTemposInPrompt("a one-twenty bpm groove", mg::ai::PromptTempoGrammar::Current, mg::ai::RequestReading::WholeWords).empty(),
              "'a one-twenty bpm groove' states no tempo in reading 2");
    }
    check(mg::ai::compilePrompt("one hundred twenty bpm techno").tempo.value_or(0) == 120, "one hundred twenty bpm reads 120");
    check(mg::ai::compilePrompt("two hundred and ten bpm").tempo.value_or(0) == 210, "two hundred and ten bpm reads 210");
    return failures;
}

struct Counting : mg::ai::PlanProvider {
    int sends = 0;
    std::string name() const override { return "counting"; }
    bool isMock() const override { return true; }
    mg::ai::ProviderResponse complete(const std::string&, const std::string&) override {
        ++sends;
        return {};
    }
};

int nosendMode() {
    // The read-back takes no provider: its only parameters are the brief, the edits and the seed.
    static_assert(std::is_same_v<decltype(&mg::ai::briefReadBack), mg::Result<mg::ai::BriefReadBack> (*)(const std::string&, const mg::ai::ReadBackEdits&, std::uint64_t)>,
                  "briefReadBack takes no provider");
    Counting counting;
    for (const char* b : {"a lazy ninety beats a minute groove in D minor", "calm piano piece in D minor", "a slow lofi hip hop beat"}) (void)readBack(b);
    check(counting.sends == 0, "0 sends on the counting mock (got " + std::to_string(counting.sends) + ")");
    return failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(brief_readback_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: brief_readback_check fields|edits|equivalent|nosend|tempo-line|planted-span|planted-edit\n");
        return 2;
    }
    const std::string mode = argv[1];
    if (mode == "planted-span") { gPlant = Plant::DropSpan; fieldsMode(); }
    else if (mode == "planted-edit") { gPlant = Plant::EditResetsTempo; editsMode(); }
    else if (mode == "fields") fieldsMode();
    else if (mode == "edits") editsMode();
    else if (mode == "equivalent") equivalentMode();
    else if (mode == "nosend") nosendMode();
    else if (mode == "tempo-line") tempoLineMode();
    else { std::printf("unknown mode %s\n", mode.c_str()); return 2; }
    if (failures) { std::printf("brief_readback_check: %d failures\n", failures); return 1; }
    std::printf("brief_readback_check: OK\n");
    return 0;
}
