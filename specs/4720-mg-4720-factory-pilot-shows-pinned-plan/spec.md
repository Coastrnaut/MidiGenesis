# Feature Specification: The Song factory Run page shows the pinned plan it asks the person to approve

**Feature Branch**: `spec/high-4720-4721` (ledger id MG-4720, spec folder `specs/4720-mg-4720-factory-pilot-shows-pinned-plan`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4720 (money; owner decision 201: a factory batch may be approved once as the exact recorded plan: every
cell's brief and prompt hash, the arm, N and the caps; any send whose bytes differ from an approved cell is refused).

## Background (facts at main b75329331c)

- The Run page's Plan button (`FactoryRunPage::plan()`, `src/gui/factory_run_page.cpp:313-352`) runs the factory runner as
  a dry run and shows the plan sha256 the runner returns, which is the sha256 of the pinned `run.json`
  (`src/ai/factory/factory_run.cpp:865`).
- The page fills the plan table's pilot column from the Pilot box (`factory_run_page.cpp:332`, `int(i) < ro.pilot`) and the
  caps line from the boxes (`:337-341`: jobs, cell cap, pilot; the pause limit from the arm file). Its run options
  (`options()`, `:299-311`) take the pilot from the box (`:304`) and give no USD-eq cap.
- When the run folder already holds a plan, the runner keeps the pinned pilot and purpose whatever the options say
  (`factory_run.cpp:456-457`) and returns the pinned plan unchanged (`:486`); it keeps the pinned USD-eq cap when none is
  given (`:462-467`). A run holds after the pinned pilot (`:858-861`, `:1779-1785`).
- So when a folder was planned with pilot 1 and the page's Pilot box says 2, the page shows two pilot rows and "pilot 2",
  the person approves the plan sha of a run with pilot 1, and the run holds after one song. A pinned USD-eq cap is never
  shown on the page.
- Jobs and the cell cap are run options, not part of `run.json` (`factory_run.cpp:827-828, 1052, 1632`), yet the page shows
  them with the plan sha as part of what is approved (comment `factory_run_page.cpp:335`). The command line takes them on
  `factory run` only (`src/cli/factory_batch_cli.cpp:50, 517-521`). The boxes can be changed after
  the plan and after the approval; the shown text does not change and Start uses the new values.
- The page's tests resolve routes through stubs (`mockOnly` and `switchable`, `tests/gui/test_factory_panel.cpp:130-155`),
  not through the studio's own resolver `factoryPanelRoutes` (`src/gui/studio_shell.cpp:1135-1165`: the scripted mock at
  `:1139`, every route other than Claude Code refused at `:1140-1141`, wired into the page at `:1527`). That resolver lives
  in an unnamed namespace; the page exposes the resolver it was given (`src/gui/factory_run_page.h:48`).

## Clarifications

### Session 2026-12-25

Autonomous run (lead decision, reversible): each question is answered with a documented default, the conservative option
on money (owner decision 201).

- Q: When the Pilot box differs from the pinned pilot, should the page refuse or quietly set the box to the pinned value? → A: Refuse, naming both values (FR-002). Quietly changing a value the person typed would show a number they did not choose; the refusal makes them look again. Setting the box to the pinned value is left to the person.
- Q: May Start or a rerun go ahead when the page has not shown a plan in this session (for example a folder approved earlier from the command line)? → A: No. Start and rerun need a plan shown on the page whose box values still match (FR-004, FR-005); otherwise they refuse with `consent.required` and the text "make the plan and read it first", nothing sent. The approval file in the folder is not touched.
- Q: How can the approval tests use the studio's resolver when its mock route has no subscription guard? → A: The page-level tests build the page with the studio's own resolver. Tests that must show the guarded consent check wrap that resolver (adding only the guard to whatever route it returns) instead of choosing routes themselves, so route choice and refusals always come from the studio's code (FR-006).
- Q: Does the USD-eq cap shown come from the plan even when the page gives none? → A: Yes. The caps line shows the pinned USD-eq cap, or "none" when the plan pins none; the page never sets or changes the cap (only `factory plan` re-pins it, factory_run.cpp:468-471).

### Session 2026-12-25 (outside spec review)

Answered by the outside judge with reversible lead defaults, the conservative option on money (owner decision 201).

- Q: Are jobs and the cell cap part of "the caps" that decision 201 approves (OD-4720-1)? → A: Yes (reversible lead default OD-4720-1, the conservative reading). A new plan pins them in `run.json` under `run_options`, so the plan sha the person approves covers them. A later start or rerun of that folder uses the pinned values; naming other values is refused with `factory.run_options_changed`, nothing written or sent; other values need a new folder. The owner may reverse this; the page-side binding of FR-004 and FR-005 then still keeps "what I read is what runs".
- Q: What about folders planned before this feature, whose `run.json` has no `run_options`? → A: They are never extended (as an older plan without a dialect, MG-4210): their plan sha is unchanged, jobs and the cell cap stay options of each start as today, and the page binds them to the shown plan (FR-004, FR-005) and says they are not pinned.
- Q: Which plans pin the run options? → A: Plans made by the Run page, `factory plan` and `factory run` on a new folder. Plans made by `factory interleave` and `factory ask` stay as today (no `run_options`); their own cell cap counts sends across runs and is out of scope.
- Q: After the studio is reopened, does Start need a new approval? → A: No new approval: Plan must be pressed again (FR-005), it shows the same plan sha for an unchanged folder, and an approval already written for that sha still covers it while it is valid (the runner's consent age rule is unchanged).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What I read is what I approve (Priority: P1)

A person opens a run folder that already holds a plan (made earlier on the page or by `factory plan`) and presses Plan.
The table and the caps line show the plan as it is pinned in the folder: which songs are the pilot, the pilot count, the
purpose and the USD-eq cap when one is pinned. If the page's own Pilot box says something else, the page refuses to show
the plan as approvable and names both numbers, so the person never approves a plan whose pilot differs from what they read.

**Why this priority**: the approval is consent to spend; a pilot of 2 read but 1 approved (or the reverse) is consent to a
different plan than the one shown.

**Independent Test**: plan a folder with pilot 1 (jobs 2, no cell cap); set the Pilot box to 2 and press Plan: refused with both numbers, no plan
sha shown, Approve unavailable, no consent written; set the box to 1: the table marks one pilot row, the caps line says
pilot 1, and approving writes consent for the pinned sha.

**Acceptance Scenarios**:

1. **Given** a folder whose plan pins pilot 1, **When** the Pilot box is 2 and the person presses Plan, **Then** the page
   refuses with code `factory.pilot_pinned`, the text names "1" (the plan) and "2" (the box), no plan sha is shown, Approve
   is not available and nothing is written or sent.
2. **Given** the same folder, **When** the Pilot box is 1 and the person presses Plan, **Then** exactly one row is marked
   pilot, the caps line says pilot 1, and the shown plan sha equals the sha256 of the folder's `run.json`.
3. **Given** a folder whose plan pins a USD-eq cap, **When** the plan is shown, **Then** the caps line names that cap; when
   no cap is pinned it says there is none.
4. **Given** a new, empty folder, **When** the person presses Plan, **Then** the plan is made with the box values, the
   pilot, jobs and cell cap are pinned in `run.json`, and the page shows them as pinned.
5. **Given** a folder whose plan pins jobs 2, **When** the Jobs box is 3 and the person presses Plan, **Then** the page
   refuses with `factory.run_options_changed` naming both values, no plan sha is shown, Approve is not available and
   nothing is written or sent.
6. **Given** a folder planned before this feature (no `run_options` in `run.json`), **When** the plan is shown, **Then**
   the caps line shows the jobs and cell cap from the boxes and says they are not pinned in this older plan, and the plan
   sha equals the sha256 of the unchanged `run.json`.

---

### User Story 2 - Changing a box after the plan withdraws it (Priority: P1)

After making the plan, the person changes the Pilot, Jobs or Cell cap box. The shown plan sha is cleared and Approve and
Start are unavailable until the plan is made again, so the caps the person reads are always the ones the run uses.

**Why this priority**: today the boxes can change after the text was read and even after approval, and Start uses the new
values.

**Independent Test**: plan a new folder with Jobs 2, change Jobs to 3: no plan sha shown, Approve and Start refused with
`consent.required`; plan again: refused `factory.run_options_changed` (the folder pins 2); set Jobs back to 2 and plan: the
same plan sha is shown again; in another new folder, plan with Jobs 3: the caps line says 3 at a time.

**Acceptance Scenarios**:

1. **Given** a shown plan, **When** the person changes the Pilot, Jobs or Cell cap box, **Then** the plan sha and table are
   cleared, the state says the plan must be made again, and Approve and Start are refused with `consent.required` until
   Plan is pressed again (and, for a folder whose plan pins the old value, Plan then refuses per FR-002 or FR-002a until
   the box matches the pin).
2. **Given** an approved plan, **When** the person changes a box and presses Start, **Then** nothing is sent and the page
   says the plan must be made and read again; the earlier approval in the folder is not changed by the page.
3. **Given** an approved plan, **When** the person presses Start or reruns a song without changing a box, **Then** the run
   starts as today, with the pinned jobs and cell cap.
4. **Given** a folder whose plan pins jobs 2, **When** `factory run` names `--jobs 3` (or another `--cap-cells`), **Then**
   it refuses with `factory.run_options_changed` and nothing is written or sent; without `--jobs` and `--cap-cells` it uses
   the pinned values.

---

### User Story 3 - The tests use the studio's own resolver (Priority: P2)

The approval tests of the Run page resolve routes through the same resolver the studio wires into the page, so a test
proves what the studio does, not what a stub does.

**Why this priority**: a stub that differs from the studio (for example one that would accept a route the studio refuses)
lets the approval gate pass in tests and fail in use.

**Independent Test**: the planted pilot test and the approval tests build the page with the studio's resolver; a Claude
Code arm with no connected Claude Code is refused with `factory.cli_missing` and nothing is sent; an API arm is refused
with `factory.route_unavailable`.

**Acceptance Scenarios**:

1. **Given** the studio's resolver and a mock arm, **When** a plan is approved and started, **Then** the scripted mock
   answers and the run records as today.
2. **Given** the studio's resolver and a Claude Code arm with no connected Claude Code, **When** Start is pressed after
   approval, **Then** the run refuses with `factory.cli_missing`, nothing is sent and nothing falls back to another route.

### Edge Cases

- A folder planned before this feature (pin without a USD-eq cap, pilot 0): the page shows "pilot none" and "USD-eq cap
  none"; a Pilot box of 0 matches.
- A folder planned by `factory plan` with another purpose (study, smoke): the purpose shown is the pinned one.
- Rerun of one song: the same pinned-pilot check as Start; a rerun sends only that song (unchanged).
- The run folder changes while a plan is shown: the plan is cleared (as today, `factory_run_page.cpp:232-236`).
- The studio is reopened after an approval: Plan must be pressed again; the same folder shows the same plan sha, and the
  approval already written for it still covers Start while it is valid (no new approval).
- A folder planned before this feature: never extended with `run_options` (its plan sha is unchanged); jobs and cell cap are
  per-start options bound to the shown plan on the page.
- An interleaved or `factory ask` folder: planned without `run_options`, as today.
- The pause limit comes from the arm, which is pinned in the plan; it is shown from the plan.
- The Pilot box larger than the number of songs: refused as today (`factory.pilot`) for a new folder; for a pinned folder
  the mismatch refusal applies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the run folder holds a plan, the Run page MUST show the pinned plan's values: the pilot rows and pilot
  count, the purpose, the USD-eq cap (or "none"), and the jobs and cell cap when the plan pins them; it MUST never show a
  box's value in place of a pinned value. For an older plan without pinned run options it shows the boxes' jobs and cell
  cap and says they are not pinned.
- **FR-002**: When the Pilot box differs from the pinned pilot, Plan MUST refuse with code `factory.pilot_pinned` and a text
  that names both values; no plan sha is shown, Approve is unavailable, nothing is written and nothing is sent.
- **FR-002a**: A new plan (made by the Run page, `factory plan` or `factory run` on a new folder) MUST pin jobs and the cell
  cap (or none) in `run.json` under `run_options`, so the plan sha covers them (OD-4720-1). When a folder's plan pins them,
  a plan, start or rerun that names other values (a page box, `--jobs` or `--cap-cells`) MUST refuse with
  `factory.run_options_changed`, naming the pinned and the given values, before any route is resolved; nothing is written or
  sent. A start or rerun that names none uses the pinned values. A plan without `run_options` is never extended with them.
  `factory plan` accepts `--jobs` and `--cap-cells` to pin them.
- **FR-003**: Start and rerun MUST apply the same checks as FR-002 and FR-002a before any route is resolved or any send
  starts.
- **FR-004**: Changing the Pilot, Jobs or Cell cap box after a plan is shown MUST clear the shown plan (sha, table and caps
  line) and make Approve and Start refuse with `consent.required` until the plan is made again.
- **FR-005**: The jobs and cell-cap values the person read with the plan MUST be the values Start uses; if they differ,
  or no plan was shown on the page in this session, Start and rerun MUST refuse with `consent.required` and nothing sent.
- **FR-006**: The Run page's approval tests MUST resolve routes through the studio's own resolver (the one the studio wires
  into the page), not a stub; the stub-only tests may remain for runner-only checks that need a guarded mock, and say so.
- **FR-007**: A planted test MUST plan a folder with pilot 1, then (a) with the Pilot box at 2 require the FR-002 refusal and
  no consent file, (b) with the box at 1 require one pilot row, "pilot 1" in the caps line, a plan sha equal to the sha256
  of `run.json`, and after approval and Start exactly one song sent before the pilot hold.
- **FR-008**: The existing rules stay: no send whose bytes differ from an approved cell; no silent fallback, provider switch
  or automatic resend; consent before the first send; the usage guard. Every refusal this feature adds
  (`factory.pilot_pinned`, `factory.run_options_changed`, `consent.required` for a withdrawn or missing shown plan) MUST
  happen before any route is resolved, MUST NOT try another route or resend anything, and MUST leave `consent.json` as it
  was. A test MUST show this for each of them, and show that the request-bytes check and the usage guard still refuse
  through the page.
- **FR-009**: New texts (the FR-002 and FR-002a refusals, the FR-004 state line, the caps-line words for the USD-eq cap,
  the pinned run options and an older plan's unpinned ones, and the new `factory plan` usage line) are owner wording.

### Key Entities

- **Pinned plan**: the folder's `run.json` (cells and their hashes, arm, pilot, purpose, optional USD-eq cap and dialect);
  its sha256 is what the approval names.
- **Run options**: jobs and cell cap. Pinned in a new plan's `run.json` (`run_options`) and covered by its sha; in an older
  plan without them, chosen per start and bound to the shown plan on the page.
- **Shown plan**: what the page displays after Plan; valid only while the boxes and the folder are unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted mismatch (pinned 1, box 2), 0 consent files are written and 0 songs are sent.
- **SC-002**: In the planted match, the pilot count and pilot rows shown equal the pinned plan in 100% of checks, and exactly
  one song is sent before the hold.
- **SC-003**: After a change of the Pilot, Jobs or Cell cap box following a plan, Approve and Start are refused until a new
  plan is shown (each of the three boxes checked).
- **SC-004**: All existing Run page tests pass; the approval tests run through the studio's resolver.
- **SC-005**: For a folder whose plan pins jobs and a cell cap, 0 starts or reruns run with other values (page and command
  line), and the plan sha of a folder planned before this feature is unchanged.
- **SC-006**: For each refusal this feature adds, 0 routes are resolved, 0 attempt folders are written and `consent.json`
  keeps its bytes.

## Assumptions

- OD-4720-1 (reversible lead default, outside spec review 2026-12-25): jobs and the cell cap are part of decision 201's "the
  caps" and are pinned in new plans (FR-002a), the conservative reading. If the owner reverses it, `run_options` is no
  longer written and the page-side binding (FR-004, FR-005) alone keeps what is read equal to what runs.
- The command line changes only as FR-002a says: `factory plan` pins `--jobs` and `--cap-cells`; `factory run` and
  `factory rerun` on a pinned folder refuse other values. `factory interleave` and `factory ask` are unchanged.
- `run.json` gains one optional field (`run_options`) in new plans only; older plans, their sha, the consent file format
  and the runner's send path are unchanged.
