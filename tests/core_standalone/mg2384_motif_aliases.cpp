// MG-2384 (extends MG-223): masking, inversion and retrograde of a motif (ac02) and plain words for the registered
// melodic builders (ac01). ac02 uses MG-223's reference motif (degrees 0,2,1,4; onsets 0,480,720,960; durations
// 480,240,240,960; span 1920) with hand-computed results, 50 random motifs for the identities and the motif with its
// third note locked. ac01 checks every alias against the built-in catalogue. Planted controls: an alias pointing at an
// unregistered builder fails ac01; retrograde without the lock guard fails ac02.
// Prints "mg2384_motif_aliases acNN: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/builder_aliases.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/motif_transforms.h"

using namespace mg::gen;
using namespace mg::gen::motif;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

Figure reference() {
    Figure f;
    f.span = 1920;
    f.notes = {{0, 0, 480, 90, false}, {2, 480, 240, 80, false}, {1, 720, 240, 70, false}, {4, 960, 960, 100, false}};
    return f;
}

Figure randomFigure(unsigned seed) {
    std::mt19937 rng(seed);
    Figure f;
    mg::Tick t = static_cast<mg::Tick>(rng() % 4) * 120;
    const int n = 2 + static_cast<int>(rng() % 6);
    for (int i = 0; i < n; ++i) {
        const mg::Tick d = 60 + static_cast<mg::Tick>(rng() % 8) * 60;
        f.notes.push_back({static_cast<int>(rng() % 15) - 7, t, d, 40 + static_cast<int>(rng() % 80), false});
        t += d + static_cast<mg::Tick>(rng() % 3) * 60;
    }
    f.span = t + static_cast<mg::Tick>(rng() % 3) * 120;
    return f;
}

bool failsWith(const mg::Result<Figure>& r, const char* code) { return !r.ok() && r.error().code == code; }

int caseAc02() {
    const Figure ref = reference();
    // Masking: keep, drop, keep, keep.
    auto m = maskFigure(ref, {true, false, true, true});
    CHECK(m.ok());
    CHECK(m.value().span == 1920 && m.value().notes.size() == 3);
    CHECK(m.value().notes[0] == ref.notes[0] && m.value().notes[1] == ref.notes[2] && m.value().notes[2] == ref.notes[3]);
    // Inversion around degree 0.
    auto inv = invertFigure(ref, 0);
    CHECK(inv.ok());
    const std::vector<int> invDeg = {0, -2, -1, -4};
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK(inv.value().notes[i].degree == invDeg[i]);
        CHECK(inv.value().notes[i].onset == ref.notes[i].onset && inv.value().notes[i].duration == ref.notes[i].duration);
        CHECK(inv.value().notes[i].velocity == ref.notes[i].velocity);
    }
    // Retrograde.
    auto rev = retrogradeFigure(ref);
    CHECK(rev.ok());
    const std::vector<mg::Tick> on = {0, 960, 1200, 1440}, du = {960, 240, 240, 480};
    const std::vector<int> deg = {4, 1, 2, 0}, vel = {100, 70, 80, 90};
    CHECK(rev.value().span == 1920 && rev.value().notes.size() == 4);
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK(rev.value().notes[i].onset == on[i] && rev.value().notes[i].duration == du[i]);
        CHECK(rev.value().notes[i].degree == deg[i] && rev.value().notes[i].velocity == vel[i]);
    }
    CHECK(validate(rev.value()).ok());
    // Identities over 50 random motifs.
    for (unsigned seed = 1; seed <= 50; ++seed) {
        const Figure f = randomFigure(seed);
        CHECK(validate(f).ok());
        const int axis = static_cast<int>(seed % 9) - 4;
        auto i1 = invertFigure(f, axis);
        CHECK(i1.ok());
        auto i2 = invertFigure(i1.value(), axis);
        CHECK(i2.ok() && i2.value() == f);
        auto r1 = retrogradeFigure(f);
        CHECK(r1.ok() && validate(r1.value()).ok());
        auto r2 = retrogradeFigure(r1.value());
        CHECK(r2.ok() && r2.value() == f);
        auto all = maskFigure(f, std::vector<bool>(f.notes.size(), true));
        CHECK(all.ok() && all.value() == f);
    }
    // Locked third note.
    Figure locked = ref;
    locked.notes[2].locked = true;
    auto li = invertFigure(locked, 0);
    CHECK(li.ok());
    CHECK(li.value().notes[2].degree == 1 && li.value().notes[0].degree == 0 && li.value().notes[1].degree == -2 &&
          li.value().notes[3].degree == -4);
    CHECK(failsWith(retrogradeFigure(locked), "motif.locked"));
    CHECK(failsWith(maskFigure(locked, {true, true, false, true}), "motif.locked"));
    CHECK(maskFigure(locked, {false, true, true, true}).ok());
    // A locked note that maps onto itself (centred in the span) is reversed without failure.
    Figure sym;
    sym.span = 960;
    sym.notes = {{0, 0, 120, 90, false}, {3, 360, 240, 90, true}, {5, 720, 120, 90, false}};
    auto rs = retrogradeFigure(sym);
    CHECK(rs.ok() && rs.value().notes[1] == sym.notes[1]);
    // Refusals.
    CHECK(failsWith(maskFigure(ref, {true, true}), "motif.bad_param"));
    CHECK(failsWith(maskFigure(ref, {false, false, false, false}), "motif.invalid"));
    CHECK(failsWith(invertFigure(ref, 65), "motif.bad_param") && failsWith(invertFigure(ref, -65), "motif.bad_param"));
    CHECK(invertFigure(ref, 64).ok() && invertFigure(ref, -64).ok());
    Figure bad = ref;
    bad.notes[1].onset = 100;  // overlaps the first note
    CHECK(failsWith(maskFigure(bad, {true, true, true, true}), "motif.invalid"));
    CHECK(failsWith(invertFigure(bad, 0), "motif.invalid"));
    CHECK(failsWith(retrogradeFigure(bad), "motif.invalid"));
    // Not added to MG-223's catalogue.
    CHECK(transformCatalog().size() == 12);
    std::printf("mg2384_motif_aliases ac02: OK masking, inversion and retrograde matched the reference results, 3 "
                "identities held over 50 motifs, locked notes kept or refused, 7 refusals typed\n");
    return 0;
}

int caseAc01() {
    const GeneratorRegistry& reg = GeneratorRegistry::builtin();
    const std::vector<std::pair<std::string, std::string>> builders = {
        {"contour_arch", "contour"}, {"contour_ascending", "contour"}, {"contour_descending", "contour"},
        {"contour_flat", "contour"}, {"contour_inverted_arch", "contour"}, {"contour_wave", "contour"},
        {"call_response", "call_response"}, {"antecedent_consequent", "call_response"}, {"question_answer", "call_response"},
        {"phrase_sentence", "phrase_form"}, {"phrase_contrasting_period", "phrase_form"}, {"phrase_compound_period", "phrase_form"},
        {"phrase_rounded", "phrase_form"}, {"phrase_sequence_to_cadence", "phrase_form"},
        {"phrase_antecedent_expansion", "phrase_form"}, {"phrase_elision", "phrase_form"}, {"phrase_truncation", "phrase_form"}};
    std::set<std::string> words, covered;
    for (const BuilderAlias& a : builderAliases()) {
        if (!reg.info(a.strategy).ok()) {
            std::fprintf(stderr, "alias '%s' names %s, which is not registered\n", a.alias.c_str(), a.strategy.c_str());
            return 1;
        }
        bool listed = false;
        for (const auto& [id, family] : builders)
            if (id == a.strategy) listed = family == a.family;
        CHECK(listed);
        CHECK(words.insert(normaliseBuilderWord(a.alias)).second);  // no alias names two builders
        covered.insert(a.strategy);
        auto r = resolveBuilder(a.alias);
        CHECK(r.ok() && r.value().strategy == a.strategy && r.value().family == a.family);
    }
    CHECK(covered.size() == builders.size());
    for (const auto& [id, family] : builders) {
        CHECK(covered.count(id) == 1);
        auto r = resolveBuilder(id);  // a catalogue name resolves to itself
        CHECK(r.ok() && r.value().strategy == id && r.value().family == family);
    }
    for (const char* w : {"Question-and-Answer", "  ROUNDED phrase", "inverted_arch", "Call Response"}) CHECK(resolveBuilder(w).ok());
    CHECK(resolveBuilder("Question-and-Answer").value().strategy == "question_answer");
    for (const char* w : {"spiral", "", "motif_fragmentation"}) {
        auto r = resolveBuilder(w);
        CHECK(!r.ok() && r.error().code == "motif.unknown_builder");
    }
    std::printf("mg2384_motif_aliases ac01: OK %zu aliases, 17 of 17 builders (6 contour, 3 phrase pairs, 8 phrase forms) "
                "named and registered, mixed-case words resolved, unknown words refused\n", builderAliases().size());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2384_motif_aliases, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2384_motif_aliases ac01|ac02\n");
        return 2;
    }
    const std::string c = argv[1];
    if (c == "ac01") return caseAc01();
    if (c == "ac02") return caseAc02();
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
