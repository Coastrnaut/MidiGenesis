# RP-224 glossary proposal (input to engineering MG-1169)

Research proposal, 2026-12-10 (EST). Not a glossary: engineering's MG-1169 owns the one shared glossary and names its
owner. These are the research terms used most in the 11 target docs (counts from `baseline.tsv`'s scan at
b5f1fae94), each with a plain definition. "Owed" means the definition must come from the writer of the doc that uses
it; this proposal does not guess. "Two meanings" marks a short form used for different things in different docs; the
glossary should keep one meaning and the docs should rename the other.

| Term | Plain definition | Used in | Note |
|---|---|---|---|
| LLM | Large language model: a text-writing AI model such as Claude or Qwen. | T2-T5, T7-T10 | most used short form (544 uses) |
| MG-NNN | An engineering feature id; engineering's feature list is `.autonomy/ledger.json`. | 9 of 11 | |
| RP-NNN | A research feature id; research's feature list is `docs/lab/paper/ledger.json`. | 10 of 11 | |
| RC1 | Release candidate 1: the frozen build whose paid and offline runs are exploratory (owner 2026-12-09). | 9 of 11 | |
| MIDI | The standard format for musical notes exchanged between music programs. | 10 of 11 | |
| SMF | Standard MIDI File: a MIDI file on disk. | T3-T5, T8-T10 | |
| MGL | The MidiGenesis plan language: the text a model writes to describe a song, which the program turns into MIDI. | 9 of 11 | |
| MCP | Model Context Protocol: the way an AI assistant calls MidiGenesis's musical tools. | T2-T5, T10, T11 | |
| CLI | Command-line interface: running the program by typed commands. | T2-T6, T11 | |
| API | Application programming interface; here mostly the paid Claude service reached over the network. | T2-T4, T7 | |
| X1..X8 | The eight numbered experiments of the report; `experiments.md` lists each with its inputs and counts. | T1-T6, T10 | |
| C01..C20 | Claim ids of the assertion outline (`assertionoutline.md`): the statements the report argues. | T2-T9 | |
| R1..R4 | Reason ids under a claim, written with the claim (for example C01-R3). | T2-T8, T10 | two meanings: RP-189 also uses R1..R8 for the 8 kept records |
| E01..E63 | Entries of the experiment plan (each an offline or paid experiment run). | T2-T6, T8-T10 | two meanings: `assertionoutline.md` also uses E1..E5 (owed) |
| T1..T11 | Ids of research's 11 topic files after the document cut (RP-189). | this feature | two meanings: T1, T1b and T2 are also study names; T6 is also research's release of RC1 results |
| X06 | The closeout record of the current refactoring plan, after which retired files may go. | T1 and others | |
| P1..P5 | Paid production and cost lanes (P1 was also the earlier paid pilot in `docs/lab/p1`). | T2, T3, T6, T8-T10 | two meanings (pilot and lane) |
| PM | The project-manager session that coordinates the engineering and research sessions. | T2, T5, T6, T8-T10 | |
| FB-NNN | An entry in `findings-backlog.md`. | T10 | |
| CS-N | A candidate study in `candidate-studies.md`. | T2, T8-T10 | |
| REV-NN | An internal review audit record. | T2-T5, T8-T10 | |
| F1, F2 | Study families of the 400 USD study design. | T2, T8-T10 | two meanings: "onset F1" in literature is a score |
| A5 | The free engine-only pilot of the 400 USD study. | T2, T9-T11 | |
| RR | A later study on the same machine (RR-1a, RR-1b). | T2, T6 | owed |
| ABC | A plain-text music notation used by some compared systems. | T2-T4, T7-T9 | |
| DOI | Digital object identifier: the permanent id of a published paper. | T2, T4, T6-T8 | |
| OA | Open access: a paper free to read. | T4, T7, T10 | |
| USD, EST | US dollars; US Eastern time. | many | common, one entry each |

Counts behind the "Used in" column come from the throwaway scan described in README.md (method section); they are
indicative, not exact.
