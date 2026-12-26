// MG-4310, MG-5030: the metre of a request in words, one rule on every route (contracts/words.md of
// specs/4310-mg-4310-metre-in-words-is-read-or-warned). Offline, Qt-free. Prints "mg4310_metre_words_check: OK" or "N failures".
//   read     each sentence of the table gives one metre in generate's reader, the studio's plan, compose and the brief editor
//   named    words that speak of a metre and give none are named once on every route; counts give no line
//   write    the offline and the paid Write both refuse a brief with an open metre row, with the field and the reason
//   stored   readings 1 to 3 read as before; a new brief stores 4 only when 3 reads its text differently; the notes
//   planted  a planted reader (the older reading) fails `read` and `named`
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/brief.h"
#include "midigenesis/composer/brief.h"

namespace {
using namespace mg;
namespace br = mg::ai::brief;
int failures = 0;
bool quiet = false;
void check(bool ok, const std::string& what) {
    if (ok) return;
    if (!quiet) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
std::string text(int n, int d) { return std::to_string(n) + "/" + std::to_string(d); }

struct Row { const char* sentence; const char* metre; };  // "" = no metre is read
const std::vector<Row>& table() {
    static const std::vector<Row> rows = {
        {"a waltz", "3/4"}, {"A Slow WALTZ for piano", "3/4"}, {"three-four", "3/4"}, {"a ballad, three four time", "3/4"},
        {"in six eight", "6/8"}, {"slow piano piece in six eight with strings", "6/8"}, {"a three-four feel", "3/4"},
        {"a march in two-four", "2/4"}, {"three-quarter time", "3/4"}, {"six-eighth time", "6/8"}, {"in Seven Eight Time", "7/8"},
        {"common time", "4/4"}, {"cut time", "2/2"}, {"three beats to the bar", "3/4"}, {"2 beats per bar", "2/4"},
        {"four beats in a bar", "4/4"}, {"a waltz in 6/8", "6/8"}, {"a waltz in five-four", "5/4"}, {"in six-eight, then three-four", "6/8"},
        // note values (MG-5030) never hide a stated metre
        {"1/8 delay on the lead, in 3/4", "3/4"}, {"techno in 3/4 with a 1/8 delay on the lead", "3/4"},
        {"in three-four with a 1/16 synth line", "3/4"}, {"in 1/4 time", "1/4"}, {"1/16 hats", ""}, {"techno with a 1/16 synth line", ""},
        {"1/8 delay", ""}, {"1/4 kick", ""}, {"1/2 time feel", ""}, {"blues in 12/8 feel", "12/8"},
        // counts
        {"three four-bar phrases", ""}, {"two-four bars", ""}, {"in four eight-bar sections", ""}, {"a three-four minute song", ""},
        {"in two parts", ""}, {"in four and a half minutes", ""}, {"all in one", ""}, {"one two three four", ""},
        {"no drums in waltz time", "3/4"}, {"not a waltz", ""}, {"no waltz", ""}, {"not a slow waltz", ""}};
    return rows;
}

using Reader = std::function<ai::ConstraintSet(const std::string&)>;
const Reader kNewest = [](const std::string& t) { return ai::compileNewPrompt(t); };
composer::SongBrief typed(const std::string& t) {
    composer::SongBrief b;
    b.prompt = t;
    composer::markNewBrief(b);  // what `compose --brief TEXT` and the brief panel do
    return b;
}

void readTable(const Reader& generate) {
    for (const auto& r : table()) {
        const std::string want = r.metre, said = std::string("'") + r.sentence + "'";
        const auto c = generate(r.sentence);
        check((c.meter ? text(c.meter->first, c.meter->second) : "") == want, said + ": generate reads '" + (c.meter ? text(c.meter->first, c.meter->second) : "") + "', want '" + want + "'");
        const auto b = typed(r.sentence);
        const auto draft = composer::planDraftFromBrief(b);  // studio song create
        const std::string studio = draft.defaults.metre ? "" : text(draft.brief.meterNumerator, draft.brief.meterDenominator);
        check(studio == want, said + ": the studio's plan has '" + studio + "', want '" + want + "'");
        const auto q = composer::requestFromBrief(b, 1);  // compose
        const std::string composed = q.ok() ? text(q.value().meterNumerator, q.value().meterDenominator) : q.error().code;
        check(composed == (want.empty() ? "4/4" : want), said + ": compose has " + composed);
        const auto e = br::localBrief(r.sentence);  // the brief editor
        const bool stated = e.ok() && std::count(e.value().explicitFields.begin(), e.value().explicitFields.end(), "metre_map") == 1;
        const std::string edited = stated && !e.value().metreMap.empty() ? text(e.value().metreMap.front().num, e.value().metreMap.front().den) : "";
        check(edited == want, said + ": the brief editor has '" + edited + "', want '" + want + "'");
    }
}

int lines(const std::vector<std::string>& all) { return static_cast<int>(std::count_if(all.begin(), all.end(), ai::metreNoteLine)); }
int openMetre(const br::Brief& b) {
    return static_cast<int>(std::count_if(b.unresolved.begin(), b.unresolved.end(), [](const br::Unresolved& u) { return u.field == "metre_map"; }));
}

void namedTable(const Reader& generate) {
    struct Named { const char* sentence; const char* words; };
    for (const Named& r : {Named{"funk in seven", "in seven"}, Named{"in seven with a heavy bass", "in seven"}, Named{"a song in compound time", "compound time"},
                           Named{"an odd metre, please", "odd metre"}, Named{"in three", "in three"}, Named{"funk in seven swing", "in seven"}, Named{"in five like Take Five", "in five"},
                           Named{"three-four with strings", "three-four"}, Named{"five beats to the bar", "five beats to the bar"}}) {
        const std::string line = std::string("\"") + r.words + "\" in the text is not read as a metre; write it as a fraction, for example 7/8";
        const auto c = generate(r.sentence);
        check(lines(c.conflicts) == 1 && std::count(c.conflicts.begin(), c.conflicts.end(), line) == 1, std::string("'") + r.sentence + "': one line naming \"" + r.words + "\"");
        const auto notes = composer::requestNotes(typed(r.sentence));
        check(std::count(notes.begin(), notes.end(), line) == 1, std::string("'") + r.sentence + "': compose and studio song create name it");
        const auto e = br::localBrief(r.sentence);
        check(e.ok() && openMetre(e.value()) == 1, std::string("'") + r.sentence + "': the metre stands open in the brief editor");
    }
    for (const char* t : {"steady metre in 3/4", "in two parts", "in four sections", "three four-bar phrases", "all in one", "a slow waltz", "a time to dance", "in four and a half minutes",
                          "a song in two languages", "in five languages", "in sixteen steps", "in seven or eight bars"}) {
        check(lines(generate(t).conflicts) == 0 && lines(composer::requestNotes(typed(t))) == 0, std::string("'") + t + "': no line");
        const auto e = br::localBrief(t);
        check(e.ok() && openMetre(e.value()) == 0, std::string("'") + t + "': nothing open in the brief editor");
    }
    const auto no = generate("a ballad, not a waltz");
    check(lines(no.conflicts) == 1 && !no.meter && (!no.genre || no.genre->find("waltz") == std::string::npos), "'not a waltz': no metre, one line and no waltz preset");
    const auto e = br::localBrief("funk, not a waltz");
    check(e.ok() && openMetre(e.value()) == 0, "'not a waltz' leaves nothing open");
    auto field = typed("funk in seven");
    field.meter = composer::Meter{7, 8};
    check(composer::requestNotes(field).empty(), "a set metre field answers the line");
}

void writeRefuses() {
    auto open = br::localBrief("funk in seven at 104 bpm");
    check(open.ok(), "the brief is made");
    if (!open.ok()) return;
    const auto refused = br::offlineRequest(open.value());
    check(!refused.ok() && refused.error().code == "brief.unresolved" && refused.error().message.find("metre_map: \"in seven\" in the text is not read as a metre") != std::string::npos,
          "the offline Write refuses and says why: " + (refused.ok() ? std::string("accepted") : refused.error().message));
    const auto paid = br::readyToWrite(open.value());
    check(!paid.ok() && !refused.ok() && paid.error().message == refused.error().message, "the paid Write's rule gives the same words");
    br::Brief set = open.value();  // what the metre field does
    set.metreMap = {br::MetreRow{1, 7, 8}};
    set.explicitFields.push_back("metre_map");
    set.inferredFields.erase(std::remove(set.inferredFields.begin(), set.inferredFields.end(), "metre_map"), set.inferredFields.end());
    br::recheck(set);
    const auto plan = br::offlineRequest(set);
    check(plan.ok() && plan.value().request.meterNumerator == 7 && plan.value().request.meterDenominator == 8, "after 7/8 is set the offline Write has 7/8");
    br::Brief unreadable = set;  // "waltz" typed into the metre field: the old metre stays in the brief, with an open row
    unreadable.unresolved.push_back(br::Unresolved{"metre_map", "cannot read the metre; write 4/4 or 1:4/4, 9:3/4"});
    const auto old = br::offlineRequest(unreadable);
    check(!old.ok() && old.error().message.find("cannot read the metre") != std::string::npos, "an unreadable metre field is refused, never composed in the old metre");
}

std::string planOf(const std::string& t, int reading) {
    composer::SongBrief b;
    b.prompt = t;
    b.reading = reading;
    const auto r = composer::requestFromBrief(b, 1);
    return r.ok() ? text(r.value().meterNumerator, r.value().meterDenominator) : r.error().code;
}
void storedReadings() {
    struct Old { const char* sentence; const char* two; const char* three; const char* four; };
    for (const Old& r : {Old{"three-four", "4/4", "4/4", "3/4"}, Old{"in six eight", "4/4", "4/4", "6/8"}, Old{"not a waltz", "3/4", "3/4", "4/4"},
                         Old{"techno with a 1/16 synth line", "1/16", "1/16", "4/4"}, Old{"a waltz", "3/4", "3/4", "3/4"}}) {
        check(planOf(r.sentence, 2) == r.two && planOf(r.sentence, 3) == r.three && planOf(r.sentence, 4) == r.four,
              std::string("'") + r.sentence + "': readings 2, 3, 4 give " + planOf(r.sentence, 2) + " " + planOf(r.sentence, 3) + " " + planOf(r.sentence, 4));
        composer::SongBrief unmarked;
        unmarked.prompt = r.sentence;
        const auto q = composer::requestFromBrief(unmarked, 1);
        check(q.ok() && text(q.value().meterNumerator, q.value().meterDenominator) == r.two, std::string("'") + r.sentence + "': an unmarked brief is composed as before");
        check(!composer::readingNote(unmarked).empty(), std::string("'") + r.sentence + "': an unmarked brief gets the note");
    }
    check(!typed("jazz in D minor").reading, "a text that all readings read alike stores no number");
    for (const char* t : {"A Waltz", "jazz in C sharp minor", "techno with 1/16 hats"}) check(typed(t).reading == 3, std::string("'") + t + "' still stores 3");
    for (const char* t : {"three-four", "funk in seven", "not a waltz", "1/8 delay on the lead, in 3/4"}) check(typed(t).reading == 4, std::string("'") + t + "' stores 4");
    composer::SongBrief waltz;
    waltz.prompt = "a waltz";
    check(composer::readingNote(waltz).find("its plan keeps the default metre, not \"waltz\" (3/4); add \"reading\": 3 ") != std::string::npos,
          "the note of an unmarked waltz: " + composer::readingNote(waltz));
    waltz.meter = composer::Meter{3, 4};
    check(composer::readingNote(waltz).empty(), "a set metre field needs no note: " + composer::readingNote(waltz));
}

int caught(const std::function<void()>& run) {
    failures = 0;
    quiet = true;
    run();
    quiet = false;
    const int n = failures;
    failures = 0;
    return n;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4310_metre_words_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "read";
    if (mode == "read") readTable(kNewest);
    else if (mode == "named") namedTable(kNewest);
    else if (mode == "write") writeRefuses();
    else if (mode == "stored") storedReadings();
    else if (mode == "planted") {
        const Reader three = [](const std::string& t) { return ai::compilePrompt(t, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, ai::RequestReading::NoteValues); };
        const int a = caught([&] { readTable(three); }), b = caught([&] { namedTable(three); });
        check(a > 0 && b > 0, "the older reading in one route is caught: " + std::to_string(a) + " and " + std::to_string(b));
    } else check(false, "unknown mode " + mode);
    if (failures) std::printf("mg4310_metre_words_check: %d failures\n", failures);
    else std::printf("mg4310_metre_words_check: OK\n");
    return failures ? 1 : 0;
}
