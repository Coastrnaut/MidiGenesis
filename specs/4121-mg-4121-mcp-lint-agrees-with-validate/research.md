# Research: MG-4121

## R1 Where the fix goes
- Decision: in the `mgl.lint` handler (src/mcp/tools/mgl_tools.cpp), which calls `checkPlan` once and adds its errors.
- Rationale: `checkPlan` is what `mgl.validate` runs (mgl_tools.cpp:116-127). It already includes the engine stage
  (src/mgl/editor.cpp:388-395), so lint's own `previewCompile` plus `runEngineStage` (mgl_tools.cpp:189-193) are
  replaced, and there is still one strict compile per call. The command line `mgl validate --lint` and the studio check
  validate first, so `lintPlan`'s contract stays.
- Alternatives: add the semantic errors inside `lintPlan` (changes every lint reader and the CLI's printed output); call
  `mgl.validate` from the client (does not fix the tool).

## R2 Duplicates
- Decision: a check error whose code, line and column match an existing finding is not added again.
- Rationale: lint's own rules have their own `lint.*` codes, so today no check error has a twin. The rule keeps the answer
  stable if a code is ever shared.

## R3 Answer for a plan that fails only in the engine stage
- Decision: same errors as today. The engine-stage errors of `checkPlan` carry the same code, line, message and hint as
  `runEngineStage`'s (editor.cpp:389-393 pushes them unchanged). The flags come from `checkPlan.flags`, the same
  `EngineStage.flags`.
- Check: both are run on the same document with no base, so they compile the same plan.

## R4 The archived branch in the launch test
- Decision: create a branch `old` with the workspace service, close the store, mark it archived with one SQL UPDATE on the
  temporary workspace database (Qt SQL, already linked through mg_workspace_qt), then launch.
- Rationale: there is no archive call in the service (store.h:56 holds the field; only imports set it). The update touches
  only the test's own temporary folder.

## R5 The option given twice
- Decision: refuse at the second occurrence while reading the arguments, exit 2, "--grant-merge given more than once",
  before the workspace is opened.
- Alternatives: keep the last (today, silent); keep the first (still silent).

## R6 Planted faults
- AC-1, AC-3: the check holds a copy of today's handler computation (lintPlan + engine stage when the preview passes)
  and shows it answers ok for the three planted plans. The new answer must differ from it on those plans and agree with
  it on the valid plans.
- AC-2: the same copy over the invalid fixtures must be ok on at least one plan that validate refuses. This proves the
  corpus catches the fault.
- AC-3: a planted extra finding on one valid plan's answer must show as a difference.
- AC-4: the branch `old` is launched once before it is archived and starts (control). After the archived mark the same
  launch must exit 2, so the refusal comes only from the archived check. For the option twice, a launch with only the
  second name is the control and starts.
