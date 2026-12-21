// MG-3110 backlog.mg_3110.ac01_unused_words: two briefs that differ only in a word the composer does not know give the same
// plan, and that word is named; a brief that adds a supported constraint changes the plan, and no added word is named. The
// same judge reads the product and three planted composers, which it must reject: a silent one, one that names a used word,
// one that ignores the constraint. Qt-free, offline.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/composer/brief.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using Words = std::vector<std::string>;

composer::SongBrief brief(const std::string& text) {
    composer::SongBrief b;
    b.prompt = text;
    return b;
}

// What the composer is asked for, without the title.
std::string planOf(const std::string& text) {
    const auto r = composer::requestFromBrief(brief(text), 7);
    if (!r.ok()) return "refused: " + r.error().message;
    const auto& q = r.value();
    std::string s = q.preset + "|" + (q.tempo ? std::to_string(*q.tempo) : "-") + "|" + (q.key ? std::to_string(q.key->tonic) + q.key->scale : "-") + "|" +
                    std::to_string(q.meterNumerator) + "/" + std::to_string(q.meterDenominator);
    for (const auto& x : q.sections) s += "|" + x.label + ":" + std::to_string(x.bars);
    for (const auto role : q.roles) s += "|" + std::to_string(static_cast<int>(role));
    return s;
}

struct Composer {
    std::function<std::string(const std::string&)> plan;
    std::function<Words(const std::string&)> unused;
};

struct Pair {
    std::string base, longer;
    std::string named;  // the word that must be added to the note; "" when the longer brief adds a constraint
};

const std::vector<Pair> kPairs = {
    {"a jazz song at 100 bpm", "a jazz song at 100 bpm with bagpipes", "bagpipes"},
    {"a rock song in E minor", "a spicy rock song in E minor", "spicy"},
    {"a pop song for piano", "a pop song for piano, dark", "dark"},
    {"techno, 2 minutes", "techno, 2 minutes, mostly", "mostly"},
    {"a waltz at 90 bpm", "a crispy waltz at 90 bpm", "crispy"},
    {"a song at 100 bpm", "a jazz song at 100 bpm", ""},
    {"a jazz song", "a jazz song at 133 bpm", ""},
    {"a jazz song", "a jazz song in F# minor", ""},
    {"a jazz song", "a jazz song in 7/8", ""},
    {"a jazz song", "a jazz song of 5 minutes", ""},
    {"a jazz song", "a jazz song with flute", ""}};

std::string show(const Words& words) {
    std::string s;
    for (const auto& w : words) s += (s.empty() ? "" : ", ") + w;
    return "[" + s + "]";
}

std::string judge(const Composer& c) {
    for (const auto& p : kPairs) {
        const Words before = c.unused(p.base), after = c.unused(p.longer);
        const bool samePlan = c.plan(p.base) == c.plan(p.longer);
        const std::string at = "'" + p.longer + "': ";
        if (!before.empty()) return "'" + p.base + "' names " + show(before);
        if (!p.named.empty()) {
            if (!samePlan) return at + "the word changed the plan";
            if (after != Words{p.named}) return at + "names " + show(after) + ", expected " + p.named;
        } else {
            if (samePlan) return at + "the constraint did not change the plan";
            if (!after.empty()) return at + "names " + show(after);
        }
    }
    return {};
}
}  // namespace

MG_TEST_MAIN(unused_brief_words_check) {
    const auto unused = [](const std::string& text) { return composer::unusedBriefWords(brief(text)); };
    const Composer product{planOf, unused};
    const std::string verdict = judge(product);
    if (!verdict.empty()) std::fprintf(stderr, "%s\n", verdict.c_str());
    CHECK(verdict.empty());

    // known words that change nothing, titles, repeated words
    CHECK(unused("a jazz song with piano and keys").empty());
    CHECK(unused("a progressive trance song").empty());
    CHECK(unused("a pop song called \"Bagpipes at Dawn\"").empty());
    CHECK((unused("Wobbly pop song, wobbly and SHINY") == Words{"Wobbly", "SHINY"}));
    CHECK(unused("").empty());

    // a word between two others is not taken out of the text: "90 bpm" is not made up
    CHECK((unused("a jazz song at 90 crispy bpm") == Words{"90", "crispy"}));

    // what replaces the text makes its words unused
    CHECK((composer::unusedBriefWords(brief("a jazz song"), "pop") == Words{"jazz"}));
    auto fields = brief("a jazz song at 100 bpm");
    fields.tempo = 90;
    CHECK((composer::unusedBriefWords(fields) == Words{"100"}));

    // the longest brief
    std::string text = "a jazz song at 100 bpm";
    std::size_t count = 0;
    while (text.size() < 16000) text += " qq" + std::to_string(count++);
    const auto start = std::chrono::steady_clock::now();
    const Words many = unused(text);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::printf("%zu unused words of %zu bytes in %.2f s\n", many.size(), text.size(), seconds);
    CHECK(many.size() == count && seconds < 5.0);

    const Composer planted[] = {{planOf, [](const std::string&) { return Words{}; }},
                                {planOf, [&](const std::string& t) { auto w = unused(t); if (t.find("jazz") != std::string::npos) w.push_back("jazz"); return w; }},
                                {[](const std::string&) { return std::string("the same plan"); }, unused}};
    for (const auto& p : planted) {
        const std::string why = judge(p);
        std::printf("planted: %s\n", why.c_str());
        CHECK(!why.empty());
    }
    std::printf("unused_brief_words_check: OK, %zu pairs, 3 planted composers rejected\n", kPairs.size());
    return 0;
}
