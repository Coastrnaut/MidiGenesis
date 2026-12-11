# REV-09 narrowings

Research audit follow-up, 2026-12-09. Acts on [rev09-evidence-separation.md](rev09-evidence-separation.md) (section 5) and [rev09-evidence-separation.csv](rev09-evidence-separation.csv).

Scope: the 8 reasons with no direct work (C03-R4, C07-R3, C09-R1, C09-R4, C12-R2, C12-R3, C18-R3, C19-R1), the 6 padded reasons (C07-R1, C07-R2, C07-R3, C08-R1, C08-R3, C09-R1) and the C12 claim, whose counted evidence is all from outside music.

Rules followed:

- Each change adds one plain sentence that names the evidence status: design rationale, background, or evidence from outside music.
- No source was added or removed. No link, directness rating, status or count changed. The register still counts 392 links from 317 works, 196 of them indirect.
- Directness numbers are REV-02 ratings as tabulated in the REV-09 CSV.
- Each change has a wording_log entry in its claim JSON, source tag "REV-09 narrowing".
- manuscript.md is not touched here.

Files: docs/lab/paper/evidence/literature/C03, C07, C08, C09, C12, C18, C19 .json; docs/lab/paper/argument-nodes/ for the same claims. Derived files regenerated with python -I tools/integrate.py: assertionoutline.md, counterarguments.md, redteam-register.json and redteam-register.md (evidence-register.json did not change).

## C03: C03-R4

Added: This reason is design rationale with background support: REV-02 rates none of its six counted links direct, and four of them come from machine learning outside music.

Old text:

> Because a procedural engine with a recorded plan, seed and fixed build reproduces its output by design (shown by the project's determinism tests, not by the counted literature), while the LLM planning stage does not reliably do so (hosted LLMs varied between runs at temperature 0 with fixed seeds, and outputs change with GPU type, count and batch size; this variance is evidenced by counted links under C11-R1, not here), reproducibility holds only from a recorded plan onward; sampling several seeds rather than one keeps a single seed from deciding a comparison, on evidence from trained models only (no link measures a procedural engine; all six counted links concern trained-model seed variance or sample-count bias and are indirect; in them, runs with every seed fixed still varied, and for a fixed model the sampling-seed share of variance was small).

New text:

> Because a procedural engine with a recorded plan, seed and fixed build reproduces its output by design (shown by the project's determinism tests, not by the counted literature), while the LLM planning stage does not reliably do so (hosted LLMs varied between runs at temperature 0 with fixed seeds, and outputs change with GPU type, count and batch size; this variance is evidenced by counted links under C11-R1, not here), reproducibility holds only from a recorded plan onward; sampling several seeds rather than one keeps a single seed from deciding a comparison, on evidence from trained models only (no link measures a procedural engine; all six counted links concern trained-model seed variance or sample-count bias and are indirect; in them, runs with every seed fixed still varied, and for a fixed model the sampling-seed share of variance was small). This reason is design rationale with background support: REV-02 rates none of its six counted links direct, and four of them come from machine learning outside music.

## C03: node C03.md

Old: seed evidence: trained models only;

New: R4 is design rationale with no direct link; its seed evidence comes from trained models only;

## C07: C07-R1

Added: The evidence is thin: one counted link is direct (an LLM music editor tested with constructed faults), and the other three are database background from outside music, so the reason rests mainly on design rationale.

Old text:

> Because a commit-time check against the revision a proposal was based on refuses proposals prepared before an intervening commit (the counted support is database concurrency control, and the one music-editor study refuses constructed fingerprint mismatches, not observed concurrent staleness), it detects staleness only for what it compares: the shipped check compares the whole branch head, so it also refuses a part written against a since-changed harmony on the same branch, but it refuses valid disjoint proposals too (rate unmeasured), and semantic dependencies across units are not checked when draft branches are merged (a check over declared dependencies, such as a part against the harmony it was written for, is the finer alternative; in program merges textual checks miss semantic conflicts, Sousa et al. 2018). Every edit, manual ones included, passes this one compare-and-commit check, so an agent proposal prepared against a head that a human commit has since moved is refused; agents cannot commit to main and work on draft branches, whose promotion to a moved branch uses a three-way merge whose conflict behaviour under interleaved editing is untested. The guarantee is therefore designed for turn-taking or branch-based work, not continuous co-editing. With paid model proposals, each refused valid proposal also discards billed inference; agent concurrency preprints show this direction (CoAgent: optimistic aborts cost 1.83 times serial tokens on workloads where an abort restarts the whole agent run), but MidiGenesis refuses one proposal and does not resend it, so that multiplier does not transfer and the MidiGenesis cost is unmeasured.

New text:

> Because a commit-time check against the revision a proposal was based on refuses proposals prepared before an intervening commit (the counted support is database concurrency control, and the one music-editor study refuses constructed fingerprint mismatches, not observed concurrent staleness), it detects staleness only for what it compares: the shipped check compares the whole branch head, so it also refuses a part written against a since-changed harmony on the same branch, but it refuses valid disjoint proposals too (rate unmeasured), and semantic dependencies across units are not checked when draft branches are merged (a check over declared dependencies, such as a part against the harmony it was written for, is the finer alternative; in program merges textual checks miss semantic conflicts, Sousa et al. 2018). Every edit, manual ones included, passes this one compare-and-commit check, so an agent proposal prepared against a head that a human commit has since moved is refused; agents cannot commit to main and work on draft branches, whose promotion to a moved branch uses a three-way merge whose conflict behaviour under interleaved editing is untested. The guarantee is therefore designed for turn-taking or branch-based work, not continuous co-editing. With paid model proposals, each refused valid proposal also discards billed inference; agent concurrency preprints show this direction (CoAgent: optimistic aborts cost 1.83 times serial tokens on workloads where an abort restarts the whole agent run), but MidiGenesis refuses one proposal and does not resend it, so that multiplier does not transfer and the MidiGenesis cost is unmeasured. The evidence is thin: one counted link is direct (an LLM music editor tested with constructed faults), and the other three are database background from outside music, so the reason rests mainly on design rationale.

## C07: C07-R2

Added: The evidence is thin: one counted link is direct (an LLM music editor, in memory), and the other four are database background from outside music.

Old text:

> Because atomic commit, as designed, applies all of a proposal or none of it, a refused or failed proposal is never written to the committed store and previously accepted state stays unchanged (former R4, now a corollary). This is a design property: MidiGenesis implements it in memory and on a SQLite-backed save path that no paper experiment has crash-tested, storage studies find such update protocols commonly broken in mature systems, so crash-time atomicity is not claimed, and effects outside the store are not covered.

New text:

> Because atomic commit, as designed, applies all of a proposal or none of it, a refused or failed proposal is never written to the committed store and previously accepted state stays unchanged (former R4, now a corollary). This is a design property: MidiGenesis implements it in memory and on a SQLite-backed save path that no paper experiment has crash-tested, storage studies find such update protocols commonly broken in mature systems, so crash-time atomicity is not claimed, and effects outside the store are not covered. The evidence is thin: one counted link is direct (an LLM music editor, in memory), and the other four are database background from outside music.

## C07: C07-R3

Added: This is design rationale: REV-02 rates none of the three counted links direct, and all three are database and groupware background from outside music.

Old text:

> Because locks enforced by the workspace at commit time refuse any proposal from an agent actor (in-app roles and MCP) that changes a locked unit as the check defines it, whether or not the model honours them, locked material stays as accepted at that grain (for a locked section the commit compares the section record, not the notes in its bars; those notes are protected only by MGL region operations, which refuse edits overlapping a locked section, or by a region lock, so an envelope-level proposal that changes them is accepted). Only the person may change locks, and the person is identified by host, not authenticated: the command line and GUI always act as the person, so a script or model driving the command line can clear a lock and change the unit in one lock_change commit recorded as the person's (a fix is planned after the pin). The grain of the lock (section, track, bar region, note or chord) sets how many valid proposals are also refused, that false-refusal rate is unmeasured, and no evaluation of user-set locks in music software was found in the logged search (RP-064): the counted support is by analogy from database and groupware concurrency control, and no counted study tests locks in music or AI co-creation tools.

New text:

> Because locks enforced by the workspace at commit time refuse any proposal from an agent actor (in-app roles and MCP) that changes a locked unit as the check defines it, whether or not the model honours them, locked material stays as accepted at that grain (for a locked section the commit compares the section record, not the notes in its bars; those notes are protected only by MGL region operations, which refuse edits overlapping a locked section, or by a region lock, so an envelope-level proposal that changes them is accepted). Only the person may change locks, and the person is identified by host, not authenticated: the command line and GUI always act as the person, so a script or model driving the command line can clear a lock and change the unit in one lock_change commit recorded as the person's (a fix is planned after the pin). The grain of the lock (section, track, bar region, note or chord) sets how many valid proposals are also refused, that false-refusal rate is unmeasured, and no evaluation of user-set locks in music software was found in the logged search (RP-064): the counted support is by analogy from database and groupware concurrency control, and no counted study tests locks in music or AI co-creation tools. This is design rationale: REV-02 rates none of the three counted links direct, and all three are database and groupware background from outside music.

## C07: node C07.md

Old: Crash-time atomicity, persistent user locks,

New: R1-R3 rest mainly on database and groupware background from outside music; R3 has no direct link (design rationale). Crash-time atomicity, persistent user locks,

## C08: C08-R1

Added: The evidence is thin: one counted link is direct (Raffel and Ellis), and the other two are toolkit design statements counted as background.

Old text:

> Because standard MIDI note, timing and tempo events are a pervasive interchange layer read by common toolkits (MusPy, Partitura) and written by at least one (MusPy); beyond that layer what survives depends on the writer and the reader: key events are often omitted or a default C major, meter rests on a 4/4 default and a first-tick convention, track and instrument names are not standardized, notation-program exports can carry malformed events (implausible time signatures, zero-length notes), and converters render the same MIDI into different notation, so cross-tool inspection must name its tools. This is format-level support only: no MidiGenesis export was read back by a named tool or opened in a DAW or notation editor in this paper.

New text:

> Because standard MIDI note, timing and tempo events are a pervasive interchange layer read by common toolkits (MusPy, Partitura) and written by at least one (MusPy); beyond that layer what survives depends on the writer and the reader: key events are often omitted or a default C major, meter rests on a 4/4 default and a first-tick convention, track and instrument names are not standardized, notation-program exports can carry malformed events (implausible time signatures, zero-length notes), and converters render the same MIDI into different notation, so cross-tool inspection must name its tools. This is format-level support only: no MidiGenesis export was read back by a named tool or opened in a DAW or notation editor in this paper. The evidence is thin: one counted link is direct (Raffel and Ellis), and the other two are toolkit design statements counted as background.

## C08: C08-R3

Added: The evidence is thin: one counted link is direct (Beyer and Dai, one measurement), and the other three are toolkit design statements counted as background.

Old text:

> Because MusicXML can encode notated structure (measures, voices, spelling, notation markings) that MIDI lacks, and a MusicXML-derived encoding reconstructed scores with far fewer duration and staff errors than MIDI exported by MuseScore 4.0 in one measurement, with the authors' own tokenizer rather than a third-party MusicXML reader (Beyer and Dai 2024); MusPy's qualitative comparison finds it weaker on playback data, which MIDI carries. Whether a given file carries that structure, and whether a given reader or converter keeps it, depends on the encoder and the tool: encoders differ, standard converters lost repeat signs and tremolos, MusPy does not parse most expression text, and one editor's own MusicXML export and re-import changed 3 of 20 valid edits.

New text:

> Because MusicXML can encode notated structure (measures, voices, spelling, notation markings) that MIDI lacks, and a MusicXML-derived encoding reconstructed scores with far fewer duration and staff errors than MIDI exported by MuseScore 4.0 in one measurement, with the authors' own tokenizer rather than a third-party MusicXML reader (Beyer and Dai 2024); MusPy's qualitative comparison finds it weaker on playback data, which MIDI carries. Whether a given file carries that structure, and whether a given reader or converter keeps it, depends on the encoder and the tool: encoders differ, standard converters lost repeat signs and tremolos, MusPy does not parse most expression text, and one editor's own MusicXML export and re-import changed 3 of 20 valid edits. The evidence is thin: one counted link is direct (Beyer and Dai, one measurement), and the other three are toolkit design statements counted as background.

## C08: node C08.md

Old: Meta-events defaulted;

New: R1 and R3 have one direct link each; their other links are toolkit design statements (background). Meta-events defaulted;

## C09: C09-R1

Added: REV-02 rates none of the three counted links direct (one analogous, two background), and all come from database and storage research outside music.

Old text:

> Because a write-ahead log with crash recovery is designed to return storage to the last committed transaction; this holds only when the device, the file system, fsync error handling and the application's own transaction scope behave as assumed, which measured fault-injection and trace-analysis studies often found violated (60 crash vulnerabilities in 11 applications; 13 of 15 SSDs losing data under power cuts; 17 of 22 isolation bugs from incorrect transaction use), so recovery of the MidiGenesis workspace is a design property, checked only for the faults its tests inject (process kill, simulated write failure, disk-full via the page limit, lock, read-only and permission errors), not for power loss or failed fsyncs. The storage studies cited (mostly contrary entries) justify which fault classes to test, not the robustness of this implementation (in one study's simulated crash-point tests of SQLite, ext4 with flushes and an optimistic file system recovered consistently at all 100 crash points, while ext4 without flushes left 73 of 100 inconsistent).

New text:

> Because a write-ahead log with crash recovery is designed to return storage to the last committed transaction; this holds only when the device, the file system, fsync error handling and the application's own transaction scope behave as assumed, which measured fault-injection and trace-analysis studies often found violated (60 crash vulnerabilities in 11 applications; 13 of 15 SSDs losing data under power cuts; 17 of 22 isolation bugs from incorrect transaction use), so recovery of the MidiGenesis workspace is a design property, checked only for the faults its tests inject (process kill, simulated write failure, disk-full via the page limit, lock, read-only and permission errors), not for power loss or failed fsyncs. The storage studies cited (mostly contrary entries) justify which fault classes to test, not the robustness of this implementation (in one study's simulated crash-point tests of SQLite, ext4 with flushes and an optimistic file system recovered consistently at all 100 crash points, while ext4 without flushes left 73 of 100 inconsistent). REV-02 rates none of the three counted links direct (one analogous, two background), and all come from database and storage research outside music.

## C09: C09-R4

Added: This is design rationale: REV-02 rates none of the three counted links direct (two analogous, one background), and all come from research-data archiving outside music.

Old text:

> Because a self-contained archive of a captured state in open, documented formats (score data plus machine-readable metadata) is designed to be copied to and read on another machine; archives that must re-execute code or environments often fail elsewhere or later (74% of archived R files failed to run; 55% of Docker builds failed), so the reason covers data-only snapshots; interpreting a MidiGenesis archive's tables needs its documented schema, and transfer to a second machine or another app version remains untested; a continuous-integration export with a local import and a hash comparison of the restored score is the planned first test. Transfer here means between MidiGenesis installations: revision history, branches, locks and provenance do not survive export to a DAW through MIDI or MusicXML. The caution about re-executing code comes from the contrary studies, not the counted sources (the counted, author-run CDE evaluation re-executed packages in 107 of 108 configurations), and RO-Crate supports the caution about external references; the statement about MIDI and MusicXML export is the project's own and is not tested by them.

New text:

> Because a self-contained archive of a captured state in open, documented formats (score data plus machine-readable metadata) is designed to be copied to and read on another machine; archives that must re-execute code or environments often fail elsewhere or later (74% of archived R files failed to run; 55% of Docker builds failed), so the reason covers data-only snapshots; interpreting a MidiGenesis archive's tables needs its documented schema, and transfer to a second machine or another app version remains untested; a continuous-integration export with a local import and a hash comparison of the restored score is the planned first test. Transfer here means between MidiGenesis installations: revision history, branches, locks and provenance do not survive export to a DAW through MIDI or MusicXML. The caution about re-executing code comes from the contrary studies, not the counted sources (the counted, author-run CDE evaluation re-executed packages in 107 of 108 configurations), and RO-Crate supports the caution about external references; the statement about MIDI and MusicXML export is the project's own and is not tested by them. This is design rationale: REV-02 rates none of the three counted links direct (two analogous, one background), and all come from research-data archiving outside music.

## C09: node C09.md

Old: re-executing code or environments; interpreting

New: re-executing code or environments; R1 and R4 have no direct link, and all their counted links come from outside music; interpreting

## C12: claim

Field: revised_claim.

Added: All counted evidence for these mechanisms comes from outside music (LLM serving, LLM agents, and distributed and operating systems); no counted study tests them in a music tool, so for music they are design rationale.

Old text:

> Caller-side budget reservation, per-role shares, at-most-once dispatch at the application layer and explicit stop reasons bound the number of LLM requests and, where max_tokens is declared, each call's output tokens by construction; the money bound is an estimate (a character-based input estimate priced at the base input rate, no money bound without a configured price), a call that uses more than its reservation is recorded as an overrun after the call, and later admissions count it. They make mechanically detectable incompleteness (cap, timeout, cancellation, error, unresolved dispatch) visible; they do so at a cost in completion, throughput and interactive latency, the last unmeasured because the pinned product audit records no latency; they do not reveal runs that end normally but incomplete, and no study, including ours, measures a net predictability gain for LLM music tools.

New text:

> Caller-side budget reservation, per-role shares, at-most-once dispatch at the application layer and explicit stop reasons bound the number of LLM requests and, where max_tokens is declared, each call's output tokens by construction; the money bound is an estimate (a character-based input estimate priced at the base input rate, no money bound without a configured price), a call that uses more than its reservation is recorded as an overrun after the call, and later admissions count it. They make mechanically detectable incompleteness (cap, timeout, cancellation, error, unresolved dispatch) visible; they do so at a cost in completion, throughput and interactive latency, the last unmeasured because the pinned product audit records no latency; they do not reveal runs that end normally but incomplete, and no study, including ours, measures a net predictability gain for LLM music tools. All counted evidence for these mechanisms comes from outside music (LLM serving, LLM agents, and distributed and operating systems); no counted study tests them in a music tool, so for music they are design rationale.

## C12: C12-R2

Added: This is design rationale: REV-02 rates none of the six counted links direct, and all come from LLM serving and operating-system scheduling outside music.

Old text:

> Because a per-role share caps how much of a shared budget one role can consume, it insulates the other roles' budgets from that role's overuse by construction (not their latency or completion); evidence for insulation comes from LLM serving (latency and throughput, not spend; every counted link concerns serving-side tenants, not spend shares between roles of one application, and several report that fixed per-client limits under-use capacity or throttle benign users), and static shares can starve the role that needs more, so shares should be checked before a multi-call step starts and are not shown to be better than adaptive allocation.

New text:

> Because a per-role share caps how much of a shared budget one role can consume, it insulates the other roles' budgets from that role's overuse by construction (not their latency or completion); evidence for insulation comes from LLM serving (latency and throughput, not spend; every counted link concerns serving-side tenants, not spend shares between roles of one application, and several report that fixed per-client limits under-use capacity or throttle benign users), and static shares can starve the role that needs more, so shares should be checked before a multi-call step starts and are not shown to be better than adaptive allocation. This is design rationale: REV-02 rates none of the six counted links direct, and all come from LLM serving and operating-system scheduling outside music.

## C12: C12-R3

Added: This is design rationale: REV-02 rates none of the six counted links direct, and all come from distributed systems and LLM-agent tool studies outside music.

Old text:

> Because after an uncertain failure the caller cannot know whether a remote call executed, and the provider documents no idempotency key (no counted source checks this), recording the request before dispatch and leaving any resend to the user prevents automatic resends by the application; whether the HTTP library resends below it is untested, and at the pinned Qt an HTTP/1.1 POST can be resent by Qt itself when the connection closes after the body is sent and before a reply header (this covers the plain-HTTP loopback path; whether provider calls use HTTP/2, where Qt does not resend, was not checked); outcomes after an uncertain failure stay ambiguous because the provider offers no reconciliation; this trades completion, and waiting time in an interactive session (unmeasured), for spend safety, and how often LLM API calls fail after execution is unmeasured. No counted source studies LLM API calls or billing; in one study, transparent client-side retries cut exactly-once success from 72% to 50%.

New text:

> Because after an uncertain failure the caller cannot know whether a remote call executed, and the provider documents no idempotency key (no counted source checks this), recording the request before dispatch and leaving any resend to the user prevents automatic resends by the application; whether the HTTP library resends below it is untested, and at the pinned Qt an HTTP/1.1 POST can be resent by Qt itself when the connection closes after the body is sent and before a reply header (this covers the plain-HTTP loopback path; whether provider calls use HTTP/2, where Qt does not resend, was not checked); outcomes after an uncertain failure stay ambiguous because the provider offers no reconciliation; this trades completion, and waiting time in an interactive session (unmeasured), for spend safety, and how often LLM API calls fail after execution is unmeasured. No counted source studies LLM API calls or billing; in one study, transparent client-side retries cut exactly-once success from 72% to 50%. This is design rationale: REV-02 rates none of the six counted links direct, and all come from distributed systems and LLM-agent tool studies outside music.

## C12: node C12.md

Old: bound   LLM spend by construction

New: bound   LLM spend by construction (design rationale; all counted evidence is from outside music)

## C12: node C12.md

Old: evidence mostly 2026 preprints;

New: evidence mostly 2026 preprints, all from outside music (LLM serving, agents, systems); R2 and R3 have no direct link;

## C18: C18-R3

Added: REV-02 rates none of the four counted links direct, so order profiles rest on analogous evidence from real albums and playlists, not on tests of generated albums.

Old text:

> Because track order in real albums and playlists shows small but measurable position and transition regularities against shuffled baselines (for example a position effect size of .018 on 5-track sets), while a next-song model gained nothing from order in one study and users rank order below set composition, order profiles could be stated and checked as user-chosen settings, though the post-pin album layer checks only one fixed, advisory arc template (classic-v1), a convention rather than a user choice; neither contrast between neighbours nor any arc shape is an empirically validated target. The position effects measured in real corpora are tiny (effect sizes of about .001 to .018), and no counted study tests generated sequences.

New text:

> Because track order in real albums and playlists shows small but measurable position and transition regularities against shuffled baselines (for example a position effect size of .018 on 5-track sets), while a next-song model gained nothing from order in one study and users rank order below set composition, order profiles could be stated and checked as user-chosen settings, though the post-pin album layer checks only one fixed, advisory arc template (classic-v1), a convention rather than a user choice; neither contrast between neighbours nor any arc shape is an empirically validated target. The position effects measured in real corpora are tiny (effect sizes of about .001 to .018), and no counted study tests generated sequences. REV-02 rates none of the four counted links direct, so order profiles rest on analogous evidence from real albums and playlists, not on tests of generated albums.

## C18: node C18.md

Old: R3: 0 direct.

New: R3: 0 direct (analogous evidence from real collections only; design rationale).

## C19: C19-R1

Added: This is design rationale: REV-02 rates none of the three counted links direct, and all come from scientific-workflow provenance outside music.

Old text:

> Because recorded provenance lets the person using MidiGenesis or a developer query and difference the recorded steps (plan text, seed, validated edits, and the application version stored per workspace, not per revision), for a reader who trusts the recording, since it is not tamper-evident (the counted support is three indirect scientific-workflow sources, a requirements analysis and two system studies showing that lineage can be queried or differenced under conditions such as similar traces; none addresses completeness, tamper-evidence or authorship); it does not trace material that enters through a language model's training data, which post hoc attribution does not reliably recover. Each revision records an actor (user, agent, system) and a change kind, but a model label only for agent patches and approvals, so a song compiled from a model-written plan is not marked as model-written; and because records are per revision and edits replace the whole score, attributing notes or tracks to the person or a model needs an after-the-fact score diff and is not recorded.

New text:

> Because recorded provenance lets the person using MidiGenesis or a developer query and difference the recorded steps (plan text, seed, validated edits, and the application version stored per workspace, not per revision), for a reader who trusts the recording, since it is not tamper-evident (the counted support is three indirect scientific-workflow sources, a requirements analysis and two system studies showing that lineage can be queried or differenced under conditions such as similar traces; none addresses completeness, tamper-evidence or authorship); it does not trace material that enters through a language model's training data, which post hoc attribution does not reliably recover. Each revision records an actor (user, agent, system) and a change kind, but a model label only for agent patches and approvals, so a song compiled from a model-written plan is not marked as model-written; and because records are per revision and edits replace the whole score, attributing notes or tracks to the person or a model needs an after-the-fact score diff and is not recorded. This is design rationale: REV-02 rates none of the three counted links direct, and all come from scientific-workflow provenance outside music.

## C19: node C19.md

Old: R1 has no direct support.

New: R1 has no direct support (design rationale; scientific-workflow sources from outside music).
