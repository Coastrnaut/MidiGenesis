#pragma once
// MG-224 phrase architecture: typed plans for eight classical phrase structures (formal functions, phrase
// spans, cadences, elision) and a melodic realiser with cadence goals. Pure C++20, deterministic; no Qt.
//
// Provenance: phrase typology of Caplin (Classical Form, 1998) and Schoenberg (Fundamentals of Musical
// Composition, 1967); expansion, elision and truncation after Rothstein (Phrase Rhythm in Tonal Music, 1989).
// Concepts only; original implementation.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::phrase {

enum class Structure { Sentence, ContrastingPeriod, CompoundPeriod, RoundedPhrase, SequenceToCadence, AntecedentExpansion, Elision, Truncation };
enum class Function { BasicIdea, Repetition, ContrastingIdea, NewIdea, Continuation, Sequence, Extension, Return, Cadential };
enum class Cadence { None, Half, Authentic };

struct Unit {
    Function function = Function::BasicIdea;
    int startBar = 0;           // relative to the plan start
    int bars = 1;               // >= 1
    int material = 0;           // 0 basic idea, 1 contrasting idea, 2 new idea, -1 none (cadential approach)
    int transpose = 0;          // scale steps
    Cadence cadence = Cadence::None;  // cadence at the unit's end
    bool elided = false;        // the cadence lands on the first beat of the next unit (phrase overlap)
};
struct PhraseSpan { int startBar = 0; int bars = 0; Cadence cadence = Cadence::None; };
struct CadencePoint { int bar = 0; Cadence type = Cadence::None; bool elided = false; };

struct PhrasePlan {
    Structure structure = Structure::Sentence;
    std::string name;
    int unitBars = 2;                  // 1..4
    int totalBars = 0;
    std::vector<Unit> units;           // contiguous, covering [0, totalBars)
    std::vector<PhraseSpan> phrases;   // elided phrases overlap by one bar
    std::vector<CadencePoint> cadences;
    std::string cadenceHarmony;        // recommended harmony for the harmony engine (metadata only)
};

const std::vector<Structure>& allStructures();
std::string structureId(Structure s);  // catalog suffix, e.g. "sentence"
// phrase.bad_param for unitBars outside 1..4.
Result<PhrasePlan> makePlan(Structure s, int unitBars);
// Realises one plan instance starting at `startBar`; phrase.infeasible when the register holds no tonic or dominant.
// With chord_snap on (MG-621) statements are shifted per material and `frozen`, when given, receives one flag per
// returned note: true for statement notes (the note-level snap leaves them alone).
Result<std::vector<Note>> realize(const PhrasePlan& plan, const StrategyInput& in, int startBar, RandomStream& rng, std::vector<bool>* frozen = nullptr);

// Appends the eight MG-224 strategies (phrase_*). Called at the end of registerBuiltinStrategies.
void registerPhraseArchitectureStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::phrase
