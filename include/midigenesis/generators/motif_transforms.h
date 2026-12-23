#pragma once
// MG-223 motivic transformation library: a Figure model with rests and locks, twelve transforms with documented
// identities, a generic lock guard and catalog strategies. Pure C++20, deterministic; no Qt.
//
// Provenance: textbook motivic technique (Schoenberg, Fundamentals of Musical Composition; Caplin, Classical
// Form; Krebs, Fantasy Pieces, for metric displacement and regrouping). Concepts only; original implementation.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::motif {

inline constexpr Tick kMinFigureNote = 30;  // shortest note any transform may create

struct FigureNote {
    int degree = 0;      // scale-degree index in the active key
    Tick onset = 0;      // >= 0, relative to the figure start
    Tick duration = 0;   // >= 1
    int velocity = 90;   // 1..127
    bool locked = false;
    bool operator==(const FigureNote&) const = default;
};

struct Figure {
    std::vector<FigureNote> notes;  // sorted by onset, non-overlapping, inside [0, span)
    Tick span = 0;                  // > 0 (rests allowed)
    bool operator==(const Figure&) const = default;
};

struct TransformInfo {
    std::string id;
    std::string name;
    std::string kind;      // pitch | time | structure | dynamics
    std::string identity;  // a semantic identity the transform satisfies (verified by tests)
};

// motif.invalid: no notes, non-positive span or duration, unsorted/overlapping notes, out-of-span notes, bad velocity.
Status validate(const Figure& f);
Figure fromMotif(const Motif& m);
std::vector<Note> place(const Figure& f, Tick start, const Context& ctx, int tonicPitch);

// Pitch transforms (locked notes keep their degree; the rest are transformed).
Result<Figure> expandIntervals(const Figure& f, double factor);    // factor in [1, 4]
Result<Figure> contractIntervals(const Figure& f, double factor);  // factor in [0.25, 1]
Result<Figure> rotatePitches(const Figure& f, int k);              // cyclic rotation of unlocked degrees
// Time and structure transforms (fail with motif.locked if a locked note would change).
Result<Figure> rotateRhythm(const Figure& f, int k);
Result<Figure> fragment(const Figure& f, std::size_t first, std::size_t count);
Result<Figure> recombine(const Figure& a, const Figure& b, std::size_t splitA, std::size_t splitB);
Result<Figure> interpolate(const Figure& f, int maxFill);          // maxFill in [1, 6]; gaps after locked notes untouched
Result<Figure> displace(const Figure& f, Tick offset);             // 0 <= offset <= span, cyclic
Result<Figure> augmentRational(const Figure& f, int p, int q);     // 1 <= q <= p <= 8q, q <= 8
Result<Figure> diminishRational(const Figure& f, int p, int q);    // 1 <= p <= q <= 8
// MG-1070: each pair of adjacent equal notes (the second starting where the first ends) becomes 3:1 of their sum; other
// notes are kept. Not listed in transformCatalog(). motif.invalid when no pair qualifies or a note would be shorter
// than kMinFigureNote; motif.locked when a locked note would change.
Result<Figure> dottedPairs(const Figure& f);
Result<Figure> progressiveRhythm(const Figure& f, double endFactor);  // [0.5, 2]
// Dynamics transform (locked notes keep their velocity).
Result<Figure> reinterpretMeter(const Figure& f, const std::vector<int>& groups, Tick unit);  // groups 1..8 units, unit >= 30

// MG-2384 (extends MG-223): masking, inversion and retrograde. Library functions only: not listed in transformCatalog()
// and not registered as strategies, so the catalogue and its fixtures are unchanged.
// keep has one flag per note (true keeps); dropped notes are removed and the span is kept. motif.bad_param for a wrong
// size, motif.invalid when nothing is kept, motif.locked when a locked note would be dropped.
Result<Figure> maskFigure(const Figure& f, const std::vector<bool>& keep);
// Each unlocked degree d becomes 2 * axisDegree - d (axisDegree in -64..64, else motif.bad_param); locked notes keep it.
Result<Figure> invertFigure(const Figure& f, int axisDegree);
// Time reversal inside the span: onset' = span - onset - duration, notes re-sorted; motif.locked when a locked note moves.
Result<Figure> retrogradeFigure(const Figure& f);

const std::vector<TransformInfo>& transformCatalog();

// Appends the twelve MG-223 catalog strategies (motif_*). Called at the end of registerBuiltinStrategies.
void registerMotifTransformStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::motif
