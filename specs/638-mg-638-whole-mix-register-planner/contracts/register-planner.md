# Contract: Whole-mix register planner (MG-638)

## Core API (Qt-free)

```cpp
// include/midigenesis/arrange/register_planner.h  (namespace mg::arrange)
struct RegisterBand { int low = 0, high = -1; bool valid() const; };
struct RegisterLane { std::string id; RegisterBand band; };
const std::vector<RegisterLane>& registerLanes();          // low, mid, melody, high
const RegisterLane& laneForRole(TrackRole role);            // Pad/Strings -> mid (planner may move them to high)
bool isPitchedTrack(const Track& t);                        // same rule as the analysis metric
CollisionStats registerCollisions(const Composition& c);    // == arrangement.register_collisions
ScoreRegisterPlan planScoreRegisters(const Composition& c, const ScorePlanOptions& o = {});
Composition applyScoreRegisterPlan(const Composition& c, const ScoreRegisterPlan& p);
Json scoreRegisterPlanJson(const ScoreRegisterPlan& p);

// include/midigenesis/mgl/register_plan.h  (namespace mg::mgl)
struct RegisterPlanOptions { std::vector<std::uint64_t> seeds{1, 2, 3}; const gen::GeneratorRegistry* registry = nullptr; };
RegisterPlan planRegisters(const Document& doc, const RegisterPlanOptions& o = {});   // never modifies doc
Json registerPlanJson(const RegisterPlan& p);
std::string formatRegisterPlan(const RegisterPlan& p);  // human text report
```

## Plan JSON (`registerPlanJson`, also the MCP structured result minus `parseOk`)

```json
{"ok":true,"errorCode":"","changed":true,"chosen":"lanes",
 "seeds":[1,2,3],"before":{"rates":[0.3,0.31,0.29],"mean":0.3},"after":{"rates":[0.1,0.09,0.12],"mean":0.103},
 "tracks":[{"name":"PAD","role":"pad","lane":"high","current":"C3..G4","observed":"C3..G4","suggested":"G5..A6",
            "changed":true,"fixed":false,"fixedReason":"","sustained":true,"reason":"..."}],
 "candidates":[{"name":"lanes","compiled":true,"mean":0.103,"failure":""}],
 "overlapsBefore":[{"a":"PAD","b":"KEYS","bandA":"C3..G4","bandB":"C3..C5","overlap":19,"sections":["VERSE"],
                    "collidingNotes":120,"hint":"..."}],
 "overlapsAfter":[...],
 "proposedText":"MGL 1\n...","diagnostics":[...]}
```

Bands print as `<name>..<name>` with sharps (`theory::midiPitchName`). Empty string for absent bands.

## CLI

`midigenesis mgl registers PLAN [--seeds a,b,c] [--json] [--out FILE]`

- Text: one line per track (`TRACK role lane current -> suggested (reason)`), overlap lines, then
  `registers PLAN collisions before=0.300 after=0.103 chosen=lanes changed=yes`.
- `--out FILE`: writes the proposed plan text (also when unchanged) atomically; FILE equal to PLAN (after path
  normalization) is refused with `registers.same_path`, exit 5. The input file is never written.
- Exit: 0 ok; 2 usage; 3 I/O; 4 parse; 5 validation (incl. same path, bad seeds); 6 compile.

## MCP tool `mgl.registers`

- Input: `{"source": string (1..262144), "seeds"?: integer[1..3] each 0..2147483647}`; additionalProperties false.
- Output: `{"ok","parseOk","errorCode","changed","chosen","seeds","before","after","tracks","candidates",
  "overlapsBefore","overlapsAfter","proposedText","diagnostics"}` (schema in src/mcp/mgl_tools.cpp).
- Side effect: ReadOnly; capability `mgl.read`. Never reads files, never touches a workspace. The client decides
  what to do with `proposedText`.

## Studio

- Tools > "Register planner..." (`actionRegisterPlanner`), command palette entry by the same text.
- Dialog `registerPlannerDialog` (modal): summary label `registerPlannerSummary` ("Collisions 0.30 -> 0.10 ..."),
  table `registerPlannerTable` (Track, Role, Lane, Current band, Suggested band, Shift, Status), overlap list
  `registerPlannerOverlaps`, buttons `registerPlannerApply` (disabled when unchanged) and `registerPlannerClose`.
- Apply: `StudioDocument::approve(applyScoreRegisterPlan(compAtOpen, plan), tokenAtOpen, "Register layout")`.
  Refusal text is shown in the summary label; the dialog stays open; nothing else is written.
