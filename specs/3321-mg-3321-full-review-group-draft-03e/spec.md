# Feature Specification: MG-3321 Instrument request realised or fallback named (DRAFT-03e)

**Feature Branch**: `feat/r7-g096-studio-cli`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Full-review group DRAFT-03e (1 ask, pg CX011-0073): see whether a requested instrument was used or replaced, and by what. AC-1: a supported instrument request is realised ("choir chords" with a choir program available: the chords track uses choir). AC-2: an unsupported request names its fallback program and reason." Source draft: DRAFT-03e (docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md at c16e2d982b).

## Clarifications

### Session 2026-12-22

- Q: Is the instrument line saved in a project like the key and tempo lines? → A: No; it is printed only, so saved projects stay byte-identical (recommended default, autonomous run).
- Q: Does a stored brief that names an instrument plan differently when it is replayed? → A: No. Only a new brief (generate --prompt) applies the names; a stored request or brief replayed reads them for the report but plans as before (lead brief rule: a reading change applies to new briefs only; a missing marker means the old route).
- Q: Are instrument names still listed in the "unsupported words ignored" notice? → A: No; every name of FR-001 is read and announced by its instrument line, so it is no longer listed as ignored (recommended default).
- Q: Which words bind a name to a part? → A: Only the next word, after a space or hyphen, when it is a part word of the existing reader (chords, bass, lead, pad, strings, piano, keys, guitar, brass, arp, arpeggio, drum, percussion, flute, woodwind, trumpet, horn); "choir on the chords" binds to the name's own part (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A named instrument is used (Priority: P1)

A musician types "slow hymn with choir chords". The chords part is sung by the choir sound, and the studio says so.

**Why this priority**: AC-1. Today the offline reader knows only part words (piano, strings, bass, chords) and quietly ignores "choir", so the chords play on the preset's own sound.

**Independent Test**: Plan and compose the prompt offline: the chords track uses the choir program, and the instrument entry reads realised.

**Acceptance Scenarios**:

1. **Given** "slow hymn with choir chords", **When** it is planned and composed, **Then** the chords track plays the choir program and the entry is `choir for chords: realised (program 53 Choir Aahs)`.
2. **Given** "a ballad with a cello", **When** composed, **Then** the strings part plays the cello program and the entry reads realised.
3. **Given** a planted song whose chords track plays piano for the same request, **When** the report is made, **Then** the entry is not realised and names the program used, so the planted song is rejected (the draft's failing fixture: piano with no entry).

---

### User Story 2 - An unknown instrument names its stand-in (Priority: P1)

A musician asks for "a sitar lead". There is no sitar sound; the studio says the lead plays on its usual sound instead, names that sound, and says why.

**Why this priority**: AC-2: never a silent substitution.

**Independent Test**: The entry for "sitar lead" reads fallback, names the program the lead track plays and the reason "no catalogued program for sitar".

**Acceptance Scenarios**:

1. **Given** "a sitar lead over drums", **When** composed, **Then** the entry is `sitar for lead: fallback to program 82 (synth_lead): no catalogued program for "sitar"`.
2. **Given** the same request and a report with no entry for it, **When** checked, **Then** the check rejects it (silent substitution).
3. **Given** a request whose part has no track in the song, **When** reported, **Then** the entry reads fallback with the reason "no <part> track in the song".

---

### User Story 3 - The command line shows each entry (Priority: P2)

`midigenesis generate --prompt "..."` prints one line per instrument request after it writes the song.

**Acceptance Scenarios**:

1. **Given** `generate --prompt "slow hymn with choir chords" --out x.mid`, **When** it runs, **Then** it prints `prompt instrument: choir for chords: realised (program 53 Choir Aahs)`.
2. **Given** a prompt with no instrument name, **When** it runs, **Then** no instrument line is printed (output unchanged).

### Edge Cases

- A name followed directly (space or hyphen) by a part word binds to that part ("choir chords", "cello-bass"); otherwise to the name's own part (cello: strings; clarinet: winds); a name with no part of its own (choir alone) binds to the pad part.
- A name already a part word (piano, strings, flute, trumpet, guitar, bass, lead, pad, brass) keeps today's reading and is not an instrument request, so those prompts plan exactly as before.
- The same name twice gives one entry; several names give one entry each, in prompt order (at most 8).
- Two names bound to one part: the first wins; the second reads fallback with the reason "the chords part already plays choir".
- Names are whole words, any case ("Choir", "CELLO"); "harpsichord" is not "harp".
- The historical Round1 grammar reads no instrument names (pinned benchmark reports unchanged).
- A plan made by a model, a stored plan or a brief with its own instrument list is not touched by the reader: plans carry their instruments.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The offline prompt reader MUST find instrument requests: catalogued instrument names (the product's instrument catalogue: choir, violin, cello, clarinet, french horn, electric piano, nylon guitar, clean guitar, synth bass, electric bass, synth lead, square lead, synth pad, brass section) and a fixed list of known names without a catalogued program (sitar, banjo, harp, organ, accordion, saxophone, sax, oboe, bassoon, marimba, xylophone, ukulele, harmonica, mandolin, tuba, trombone, bagpipes).
- **FR-002**: Each request MUST be bound to a part as in Edge Cases and recorded with the written word and its position. Own parts: a catalogued name takes its catalogue part (violin, cello: strings; clarinet: winds; french horn, brass section: brass; electric piano: piano; nylon guitar, clean guitar: guitar; synth bass, electric bass: bass; synth lead, square lead: lead; synth pad: pad; choir: pad). Uncatalogued: sitar, banjo, harp, mandolin, ukulele: guitar; organ, accordion: piano; saxophone, sax, oboe, bassoon, harmonica, bagpipes: winds; marimba, xylophone: lead; tuba, trombone: brass.
- **FR-003**: For a catalogued request in a new brief (generate --prompt), the offline plan MUST give that part's track the requested instrument (adding the part when the preset has none, as the existing part words do).
- **FR-004**: An instrument report MUST give, per request, the requested word, the part, the program wanted (catalogued only), the program used by that part's track in the composed song, and a status: realised when the program used equals the program wanted, else fallback with one reason, worded as in contracts/instrument-lines.md: `no catalogued program for "<word>"`, `no <part> track in the song`, `the <part> part already plays <name>`, or `the <part> track plays program N instead`.
- **FR-004a**: The names of FR-001 MUST no longer be listed in the "unsupported words ignored" notice; the instrument line announces them.
- **FR-005**: `midigenesis generate --prompt` MUST print one `prompt instrument: ...` line per entry (printed only, not saved in a project); prompts without instrument names print nothing new.
- **FR-006**: Prompts without instrument names, stored plans, stored requests or briefs replayed (not marked as a new brief) and Round1 readings MUST give byte-identical plans and songs.
- **FR-007**: Nothing is sent; no provider is contacted.

### Key Entities

- **Instrument request**: written word, position, part, catalogued instrument (or none).
- **Instrument entry**: request, program wanted, program used, status, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of catalogued requests in the check list are realised in the composed song; the planted piano song is rejected.
- **SC-002**: 100% of uncatalogued requests get a fallback entry naming the program used and the reason; a report missing an entry is rejected.
- **SC-003**: 0 plan or song changes for prompts without instrument names (every prompt of the existing prompt-key and tempo checks).

## Assumptions

- Program numbers are shown 1-based with the General MIDI name in the entry (choir is program 53, "Choir Aahs"), the convention of the existing export reports.
- No golden file changes: no CLI or core golden prompt contains an instrument name of FR-001 (checked in research).
