# Contract: MGL compile guard (MG-464)

Header: `include/midigenesis/workspace/mgl_compile_guard.h` (mg_core, namespace `mg::ws`). Pure; no Qt, no I/O.

```cpp
enum class CompileGuardOutcome { Allowed, NeedsConfirmation, Refused };
std::string_view compileGuardOutcomeName(CompileGuardOutcome o);  // allowed | needs_confirmation | refused

struct CompileGuardInput {
    PlanState planState = PlanState::None;
    bool songHasNotes = false;
    bool planValid = false;
    bool dryRunCurrent = false;
    bool confirmed = false;
};
struct CompileGuardDecision {
    CompileGuardOutcome outcome = CompileGuardOutcome::Refused;
    std::string code;     // mgl.panel.invalid | mgl.panel.dry_run_needed | mgl.panel.confirm_replace | ""
    std::string message;  // fixed text
};
CompileGuardDecision compileGuard(const CompileGuardInput& in);
std::string confirmationKey(std::string_view dryRunRevision, std::string_view versionToken, std::uint64_t seed);
```

Panel contract (`MglEditorPanel`, workspace mode): Apply = guard; NeedsConfirmation arms the key and refuses with the
message plus the dry-run change count; Apply with the armed key equal to the current key compiles (MG-328) and disarms;
`confirmationPending()` reports the armed state; any text change disarms. Legacy mode is unchanged.
