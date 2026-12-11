# Contract: MG-1073 panel and controller additions (mg_gui)

## AbAuditionController
```cpp
Status setStartBar(int bar);      // MG-1072 planAlignedAudition; refusal keeps the previous bar (ab.align.bar)
int startBar() const;             // default 1
void stop();                      // releases, external MIDI safe reset (all-notes-off), position = start bar origin
void cancel();                    // stop(), then unload the pair; play()/switchTo() -> ab.not_loaded until load()
int lastReleaseCount() const;     // releases of the last switch/stop
QString stateWord() const;        // "playing" | "paused" | "stopped" | "cleared" | "not loaded" (before any load)
```
Switch: releases first (planAlignedSwitch), same bar and beat; switching to the active side is a no-op.

## AbAuditionPanel
Controls: "Start at bar n&umber" (spin, Alt+U), "&Stop" (Alt+S), "&Quit preview" (the cancel; accessible name "Cancel
preview"; Alt+Q; Escape while focused). Alt+T and Alt+N are the Tools and Transport menu-bar access keys and are not
used (implement-time correction, see spec Clarifications). State text
includes "from bar N", the state word and "released K notes" after a switch/stop.

## CompareDock
`bool setSideA(const QString& recordHashOrEmpty)` ("" = base version); side labels say "A = base version" or
"A = candidate <short hash>". Status adds "same notes as candidate <short hash>" when applicable.

## CandidateDecisionsPanel
Row text adds "; same notes as candidate <short hash>" for a duplicate (same task, same base, equal key).

## VariantGenerationPanel
```cpp
enum class ProviderState { Available, Unavailable, ConsentDenied };
void setProviderState(ProviderState s, const QString& reason);
bool generationAllowed() const;
bool useOfflineEngine();          // the person's explicit action ("&Use offline engine", Alt+U)
QString summaryText() const;      // "D distinct of S stored"
```
rowText columns: 0 variant, 1 seed, 2 state, 3 candidate, 4 duplicate, 5 difference. The duplicate mark names the
earlier variant as numbered in the Variant column (1-based: index 0 is "variant 1").

Tests: `test_variant_generation_panel` (R8F20-AC05 UI state + counting mock = 0 calls; AC02 display), `test_ab_audition`
(R8F20-AC03 UI), `test_candidate_decisions_panel`. X06: MG-1078 adds the transport-spy assertion.
