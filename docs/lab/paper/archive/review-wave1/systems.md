# RP-179 referee report: software systems (simulated)

## Reviewer and venue lens

Simulated referee for an ICSE / FSE / EuroSys / VLDB-style venue: software systems, data integrity, versioned storage
and LLM-integrated systems. This is one report of the RP-179 simulated review panel, not a real review. Results are
read against the pinned build f30c9b8d; code locations below are at that pin.

## Claims covered

C07 (edit contracts), C08 (standard formats and roundtrip), C09 (versioned persistence), C10 (offline and remote
boundaries), C11 (provider-neutral layer), C12 (budget, at-most-once dispatch, stop reasons), C19 (provenance and
similarity screen), C20 (pinned, re-executable deterministic path).

## Summary

Most of these claims are already narrowed hard, and the paper concedes most of them as design rationale. They rest on
textbook mechanisms (optimistic validation, atomic commit, write-ahead logging, branching, least privilege, caller-side
budgets) carried over by analogy. The only measurements are X4 (240 enumerated cases from a single command-line
principal) and X1 (one machine, one build). A systems referee would accept that the paper does not oversell what it
measured. The existing red-team rounds read the literature, though, not the code at the pin, and that leaves four
problems:

1. The closest LLM-edit work now includes RevGuard (2026 preprint). It measures the protection-versus-completion
   trade-off that the paper says it lacks. Its safe whole-file replacement, which is the MidiGenesis commit form,
   completed 8 of 179 tasks.
2. Lock authority is tied to the host, and nothing authenticates the caller. Every command-line invocation counts as
   the person, so an LLM agent driving the `ws` CLI can unlock material and then edit it. That contradicts "whether or
   not the model honours them" outside the in-app and MCP paths.
3. The deterministic path is not integer-only. It calls libm transcendental functions, including inside chaotic maps.
   IEEE 754 does not fix those functions, and a measured study found that their output changed between library
   versions. On Windows that library is updated together with the operating system.
4. The wording "bounded by construction" and "hard caps" overstates the budget ledger. The ledger admits calls against
   reservations and records overruns afterwards.

A fifth point needs verification rather than rewording. At-most-once dispatch is an application-layer property, and
the HTTP library underneath has its own resend behaviour, which nothing here tests. All five can be answered by
narrower wording, by stating the mechanism, or by small offline tests. None of them needs a paid model run.

## Strengths

- Each component carries a status label, and a claims-versus-code audit (Sec 5.12) found 23 statements that needed
  correction. The measured failure literature (ALICE, fsync handling, merge conflicts, re-execution) is cited against
  the paper's own mechanisms.
- X4 states its own limits: each stale edit also reverts the intervening commits; the lock is a flag inside the
  submitted score; all controls ran before any lock existed.
- The seeded RNG is the project's own generator (splitmix64 seeding, a xoshiro-style core, rejection sampling;
  `src/core/random.cpp`). It avoids the implementation-defined `std::` distributions, which differ between standard
  libraries. The paper should state this as a design choice.
- The durability settings are the right ones: SQLite WAL with `synchronous = FULL` (`sqlite_store.cpp:1892-1902`).
  Each budget reservation runs inside a single SQLite write transaction.
- The MCP host binds the actor itself, no tool argument names an actor, path or lock change, and redirects are never
  followed (`song_workspace_tools.cpp:3-4`; `llm.cpp:68`).
- Section 9 rules out the obvious overreadings (privacy guarantee, edit safety beyond X4, cross-machine determinism).

## Major objections

**systems-01 (C07, missing comparison; new).** RevGuard (Chen et al., arXiv 2611.40161) binds LLM edits to a base
version and to declared write and preservation sets, and refuses commits on drift. Under controlled concurrency faults:

- Managed contracts committed 0 faults.
- Unguarded patch protocols committed 132 and 120 faults.
- Git three-way merge committed 123 faults despite 176 clean merges.
- Safe whole-file replacement completed 8 of 179 tasks.

MidiGenesis commits whole-score replacements against the whole branch head, which is the whole-file regime, so the
trade-off that C07 calls unmeasured has a measured analogue, and it points to low completion. RevGuard also says that
optimistic concurrency and least privilege are not its novelty. The same holds here: what C07 adds is the music domain
and the lock grain, not the mechanism. CoAgent and Khan (both preprints) formalise stale LLM proposals as a class of
concurrency anomaly.

- Answer: narrow. Add RevGuard to Sec 2.3 and Table 1, and say that the mechanisms are standard.

**systems-02 (C07-R3, overclaim; new).** `hostActor()` returns an agent only for the MCP host and the person for every
other host, including the `ws` command line (`src/workspace/commands.cpp:230-233`). The person may change locks with
`lock_change` (`service.cpp:508-517`). Any LLM agent with shell access (the project studies Claude Code over the CLI)
is therefore the person and can unlock material and then edit it. X4's single CLI principal is the person by
construction, so it cannot show that locks hold against agents.

- Answer: narrow. Suggested wording: "Locks refuse changes from agent actors (in-app roles and MCP) whether or not the
  model honours them; the person is identified by host, not authenticated, so a model that drives the command line
  acts as the person."

**systems-03 (C20-R1, contrary evidence; answer insufficient).** `RandomStream::gaussian` calls `std::log` and
`std::cos`, and the chaotic-map engines iterate `std::sin` and `std::cos` (`dynamical_systems.cpp:48-78`). In a chaotic
map a one-ulp difference grows with every step and can flip a later note choice.

- IEEE 754 does not specify transcendental functions. In Monniaux (2008, Sec 4.1) one `sin()` input gave results
  about 11.5% apart across implementations.
- In Glatard et al. (2015), changes to `expf` and `cosf` between glibc 2.5 and 2.18 accumulated in long pipelines,
  with Dice coefficients as low as 0.59.
- The Windows UCRT math library is an operating-system component serviced by Windows Update, so even re-execution on
  the same machine is exposed after an update.
- `lit/C20.json`'s rebuttal hint calls the path "integer/symbolic"; at the pin it is not.

- Answer: concede. State the libm dependence, expect byte identity only for the same binary and the same runtime
  library, add the UCRT version to the proposed cross-machine test, and correct the hint.

**systems-04 (C12-R1, overclaim; new).** The ledger admits a call by comparing its reservation with the earlier
reported usage. Afterwards it sets `overrun` when the reported tokens or cost exceed the reservation
(`provider_budget.cpp:283`, schema column `overrun`, GUI text "used more than reserved"). Spend can therefore exceed
the cap by the overrun of the calls in flight. The cap is also computed from the client's own price table and from
token counts the provider reports, which the client cannot verify (CoIn is already cited).

- Answer: narrow. Suggested wording: "bounds admitted spend to the cap, in the client's price table and the provider's
  reported usage, plus the overrun of calls in flight (recorded; rate unmeasured)". Replace "hard caps" in Sec 3.4 and
  E.4.

**systems-05 (C12-R3, method; new).** Every provider request is a `QNetworkAccessManager` POST (`llm.cpp:85`). As I
read Qt's HTTP/1.1 channel, it reconnects and resends a request when a reused connection closes before any reply bytes
arrive. I have not verified this at the pinned Qt version, and no test drops the connection after the request body is
sent. If Qt does resend, "prevents automatic duplicate (billable) execution" fails below the layer the claim describes.

Xu (2026, preprint) shows the second half of the trade-off:

- A ledger with idempotency and reconciliation gave 0/200 repeated effects, against 117/200 for simpler baselines.
- Without reconciliation, 100/100 post-effect crash outcomes stayed ambiguous.

MidiGenesis has the ledger but no reconciliation, so its uncertain outcomes stay ambiguous. Medipally (2026, preprint)
supports the no-resend choice: naive retry contradicted text already shown in 25 of 30 vLLM trials at temperature 0.

- Answer: narrow. Add one connection-drop fault-injection test, and name ambiguity as a cost alongside lost
  completion.

## Minor objections

- **systems-06 (C09-R1; already answered).** The paper already concedes design rationale and no crash-state replay
  (RP-146; Sec 3.6). It should state the WAL plus `synchronous = FULL` configuration, and whether the archive writer
  writes to a temporary file and renames it. Answer: defend.
- **systems-07 (C10-R1; already answered).** The concession stands (RP-147). A cheap OS-level egress capture (pktmon
  or a Windows Filtering Platform audit) of one offline run and one declined-consent run would observe the libraries
  Qt loads (TLS backend, certificate revocation), which are where undeclared contacts occur. Answer: concede in Future
  work.
- **systems-08 (C19-R1; new).** The provenance record is a user-writable SQLite file. A revision token is a sequence
  number plus an envelope hash, with no parent hash, chain or signature (`service.cpp:44`), and nothing is exported
  in W3C PROV. "Auditable" should become "inspectable by a reader who trusts the recording (not tamper-evident)".
  Answer: narrow.
- **systems-09 (C08-R1; answer insufficient).** No MidiGenesis export was ever read back by a named tool. Parsing the
  X1 and X8 exports with music21, Partitura and the MuseScore CLI would test this offline, and would also report the
  known silent drops. Answer: concede, or run the check.
- **systems-10 (C07-R1; answer insufficient).** With paid proposals, each false refusal discards billed inference.
  CoAgent (preprint) measured optimistic aborts at 0.95 per trial and 1.83 times serial token cost (2.33 at worst),
  and Khan (preprint) reports locking at 1.6-2.3 times. C07 should link this to C12. Answer: narrow.
- **systems-11 (C11; already answered).** "Recorded, not pinned" model versions mean that a recorded configuration is
  not a fixed one. The claim already covers this through Chen et al. and Model Equality Testing. Answer: defend.

## Questions to the authors

1. Who is "the person" on the `ws` CLI, and can an LLM agent running in a shell issue a `lock_change`?
2. Which libm calls does the offline path make for each piece? Has anyone hashed the X1 outputs on another machine or
   another UCRT version?
3. How often did the `overrun` flag fire in the exploratory provider runs, and by how much? Is the cap rechecked
   including overruns?
4. Does Qt at the pinned version resend a POST on a dropped keep-alive connection, and is that tested or disabled?
5. Could OS-level egress capture of offline and declined-consent runs replace the deferred RQ10 for those paths?
6. Has any MidiGenesis MIDI or MusicXML export been parsed by music21, Partitura or MuseScore?
7. Is the revision history protected against after-the-fact edits?

## Grade proposals

The A-D rubric is the one in the spec Clarifications.

| Claim | Grade | Reason |
|---|---|---|
| C07 | C | Conceded design property; becomes D unless systems-02 is narrowed and RevGuard is added |
| C08 | C | Format-level support only; no export read back by any tool |
| C09 | C | Conceded design rationale; regression tests only |
| C10 | C | Conceded design rationale; the cheap egress capture is missing |
| C11 | C | Design rationale; already conceded |
| C12 | D until reworded | "By construction" and "hard caps" contradicted by recorded overruns; at-most-once untested below the application layer; C once narrowed |
| C19 | C | Inspectable, not tamper-evident |
| C20 | D until narrowed | libm dependence unstated and the internal hint is inaccurate; C once conceded |

## Recommendation

Major revision. Every major objection can be answered by narrower wording plus two small offline tests (a connection
drop, and a cross-runtime hash). None requires new paid runs.

## Search record

- **Tool and spend.** All calls went through `tools/oa.py --who systems`. Spend was **0.0047 USD** (from
  `oa.py budget`), with no refusals. The pass total was 0.027 USD and about 0.18 USD remained of the daily budget.
- **Lookups (free).** Kung and Robinson 1981; Ellis and Gibbs 1989 (W4236824789); Trisovic et al. 2022
  (W3137174954); Chidambaram et al. 2013 (W2009404871); Ramalingam and Vaswani 2013 (W2114707853); Simmhan et al.
  2005; SeraEdit (0 citing works).
- **Citation chase (`cites`, newest first, 25 per page).**
  - W4236824789 (Ellis and Gibbs) gave RevGuard, CoAgent, Khan and AgentRoom.
  - W2009404871 (optimistic crash consistency) gave storage-systems work only, none on applications.
  - W2114707853 (idempotence) gave no LLM-API study.
  - W3137174954 (Trisovic) gave nothing decisive.
  - The first three `cites` calls were issued twice because a console encoding error lost their output; the repeat
    cost 0.0003 USD. Outputs are saved in `out/rp179/systems/`.
- **Keyword searches (4 of the allowed 12).**
  - "floating-point reproducibility across compilers platforms numerical results" found Glatard 2015 and Monniaux
    2008.
  - "tamper-evident provenance log integrity" found practice papers only; none was read, and systems-08 rests on
    reasoning and code.
  - "crash consistency bugs SQLite applications fault injection" found Xu 2026.
  - "automatic retry non-idempotent HTTP request duplicate execution" found Medipally 2026, which an earlier C09 red
    team had screened but not read.
- **Full text read (in `out/rp179/systems/`, via pdftotext).**
  - Whole paper: RevGuard.
  - Abstract, introduction and evaluation: CoAgent.
  - Abstract and introduction: Khan; Xu; Medipally.
  - Abstract and the relevant section: Glatard 2015; Monniaux 2008 (HAL author copy, Sec 4.1).
  - Abstract only: AgentRoom, listed as `abstract_only`.
- **Not read.** The ACM PDF of Monniaux returned a bot-check page, so the HAL author copy was used instead.
- **Code checks.** Read at f30c9b8d with `git grep` and `git show`: workspace service, commands, provider budget,
  random, dynamical systems, llm.cpp and the SQLite store.
