# Feature Specification: Evidence C10-R3 (default-deny destinations and data-flow policies)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-076, P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-076 Evidence C10-R3. Merge the scout-sys candidates for C10-R3 (Silent Egress EIT 2026;
AgentDojo arXiv 2406.13352; IsolateGPT NDSS 2025 as supports; EchoLeak AAAI Symposium Series 2025 and 'The Limits of
Information-Flow Control Enforcement for Agentic Systems' arXiv 2611.10395 as contrary) after own verification;
revision 3, merged_from, music_domain; update the argument note; writes only C10-R3 in lit/C10.json plus the C10 search
log and screening; ends implemented, awaiting re-review."

## Context and baseline

Parent work package: `specs/rp-001-evidence-round2` (RP-WP1). Claim C10: "Explicit offline and remote execution
boundaries can reduce unnecessary network disclosure." Pillar P5 in `docs/lab/paper/argument-map.md`.

Reason C10-R3, revised text in `lit/C10.json` (status narrowed): "Because default-deny (allowlisted) destinations and
data-flow policies block exfiltration paths that LLM-integrated applications otherwise expose."

Baseline on 2026-12-03 (`claim-evidence-matrix.csv`, `review-round2-C10-C11-C12-C14.json`):

- Counted links: 4, of which 1 direct.
  - Saltzer and Schroeder 1975 (doi:10.1109/PROC.1975.9939), fail-safe defaults and least privilege, indirect.
  - Greshake et al. 2023 (doi:10.1145/3605764.3623985), exfiltration channels via indirect injection, indirect.
  - CaMeL, Debenedetti et al. 2025 (arXiv 2503.18813, preprint), data-flow policies, indirect.
  - Progent (arXiv 2504.11703, preprint), default-deny tool-call policies, direct (AgentDojo attack success 39.9% to
    1.0%).
- The ledger baseline (3 verified, 0 direct) predates round 2; the acceptance target is met by counted links.
- Contrary entries: CaMeL and Progent (policies cannot stop manipulation inside allowed flows).
- The round-2 reviewer noted the transfer from tool-call policies to a network host allowlist is an analogy; no counted
  link measures a destination (host) allowlist for an LLM application.

Scout candidates (`lit/candidates/scout-sys/C10-R3.json`, revision 3, unreviewed):

| Candidate | Scout verdict | Scout directness | Cached copy named by scout |
|---|---|---|---|
| Silent Egress, IEEE EIT 2026 (doi:10.1109/eit68936.2026.11670372) | supports | direct | arXiv 2602.22450 |
| AgentDojo, NeurIPS 2024 D&B (arXiv 2406.13352) | supports | direct | arXiv 2406.13352 |
| IsolateGPT, NDSS 2025 (doi:10.14722/ndss.2025.241131) | supports | direct | arXiv 2403.04960 |
| EchoLeak, AAAI Symposium Series 2025 (doi:10.1609/aaaiss.v7i1.36899) | contrary | direct | arXiv 2509.10540 |
| Limits of IFC enforcement for agentic systems, arXiv 2611.10395 (preprint) | contrary | indirect | arXiv 2611.10395 |

`scout-contra/C10.json` holds no candidate for C10-R3.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; parent definitions from
`specs/rp-001-evidence-round2` and the lead's standing decisions reused).

- Q: What happens to the AgentDojo candidate whose scout author list belongs to another paper? → A: The work key
  (arXiv 2406.13352) and the locator decide identity. If the cached PDF is AgentDojo and the Sec 4 / Fig. 9 tool-filter
  finding is in it, the authors, title and venue are replaced from the arXiv/OpenAlex record, the correction is logged
  in screening and the search log, and the candidate is merged. If the PDF or finding does not match, it is dropped.
- Q: Is AgentDojo's tool filter evidence for a destination allowlist? → A: No, it is a pre-planned tool allowlist
  (capability list), the same analogy class as Progent; the note groups it with tool-call policies and does not count
  it as a host-allowlist measurement. Only Silent Egress can satisfy SC-002.
- Q: Is IsolateGPT (app-to-app isolation with mediated, permission-gated interfaces) a support link? → A: Yes, as a
  data-flow policy link (the reason names "data-flow policies"), with the limitation that it isolates apps, not
  network egress.
- Q: Which counterevidence must the note concede? → A: EchoLeak's relay bypass (an allowlisted host that fetches
  attacker URLs defeated a CSP allowlist in a production LLM system), together with the already-counted concession that
  policies cannot stop manipulation within allowed flows. The answer allowed is a qualifier: allowlisted hosts must not
  proxy or redirect. The IFC utility cost (arXiv 2611.10395) is recorded in `contrary` and named in the note only if
  sentences allow.
- Q: Silent Egress's "blocked all attempted egress" is an ablation with one small model and an attacker domain clearly
  outside the list; how strong may the note's wording be? → A: The note reports it as one study's ablation with one
  7B model, states the authors' own bypass caveats (compromised trusted domains, subdomain takeover, open redirects),
  and does not generalise it to all agents.

### Checklist review 2026-12-03

- Q: Which state do FR-009's 4-sentence limit, FR-013/FR-014 and SC-004 judge? → A: The argument note and entries as
  this feature wrote them (`argument_note_revision` 4, recorded in this feature's quickstart Results and the C10
  hand-off). Later edits by the lead's re-reviews (`lit/review-round3-C10.json`, `review-round4-C10.json`,
  `review-round5-C10.json`), the RP-147 red team (`lit/redteam-C10.json`, entries with `merged_from:
  "redteam-RP-147"`) and the RP-127 argument node are governed by those files and the RP-127 word budget, and each such
  change is logged in `wording_log` with the prior text; they do not reopen this feature.
- Q: What does "counted or newly merged" mean, and how are counts reported? → A: Counted = accepted by the lead's
  re-review and listed in `claim-evidence-matrix.csv`; newly merged = merged by this feature after passing FR-001 to
  FR-003 (resolved identity, full text cached and hashed, locator read). Abstract-only or unverified works are never
  merged and never cited. Counts are always reported as counted and newly merged separately (FR-012).
- Q: Can every success criterion be checked from recorded files? → A: SC-001 to SC-004 from `lit/C10.json`,
  `lit/screening-C10.csv`, `lit/search-log-C10.jsonl` (rows and lines tagged with this feature's RP ID) and the
  recomputed sha256 of `docs/pdf/<cache_file>`; SC-005 from `git status` / the lead's commit diff. `docs/pdf` is the
  cache of record; `out/paper-cache` is only the umbrella's legacy fallback named in FR-002.
- Q: Privacy and access rules? → A: The OpenAlex key is read from the key file at call time and sent only as a bearer
  header, never printed, logged or written; no personal data is sent; lawful open access only, no paywall bypass;
  arXiv fetches at least 3 s apart with a 60 s wait on HTTP 429; no keyless OpenAlex fallback after a 429.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A destination allowlist is measured for an LLM agent, not only argued by analogy (Priority: P1)

The lead needs C10-R3 to include at least one study that measures a network-destination allowlist (not only tool-call
policies) for an LLM agent, so the reviewer's "analogy" caveat can be narrowed. Silent Egress (a tool-time domain
allowlist blocked all attempted egress in its ablation) is the candidate that does this.

**Why this priority**: MidiGenesis's boundary is a host allowlist; the counted direct link governs tool calls.

**Independent Test**: reason C10-R3 in `lit/C10.json`; every new link has identity fields, a `docs/pdf` cache path
with a matching sha256, a locator, a paraphrased finding, directness, `music_domain`, `revision: 3`, `merged_from`.

**Acceptance Scenarios**:

1. **Given** the three supporting candidates, **When** each passes identity, cache and locator checks, **Then** it is
   merged into `links` with all scout fields kept and the three added fields.
2. **Given** a candidate fails a check (for example a mismatched author list), **When** screening runs, **Then** it is
   corrected from the resolved record if the work itself is right, or dropped, and the decision is logged.
3. **Given** a work already present in C10-R3, **When** merging, **Then** it is skipped and logged.

### User Story 2 - Allowlist bypasses and policy utility costs are conceded (Priority: P1)

The lead needs the strongest counterevidence recorded and conceded: EchoLeak shows an allowlisted host that relays
requests defeated a CSP allowlist in a production LLM system, and IFC limits show strict data-flow policies cost
utility.

**Why this priority**: the owner's outline rules require counterarguments answered or conceded; a host allowlist that
includes a relaying host would fail the same way.

**Independent Test**: EchoLeak and the IFC-limits preprint sit in C10-R3 `contrary` with bearings; the argument note
names the relay bypass and states the qualifier (allowlisted hosts must not proxy or redirect).

**Acceptance Scenarios**:

1. **Given** verified contrary candidates, **When** merged, **Then** each sits in `contrary` with locator, finding,
   bearing, `revision: 3`, `merged_from`, `music_domain`.
2. **Given** the merged set, **When** the note is rewritten, **Then** it is 4 sentences or fewer, cites only counted
   or newly merged works, and concedes the strongest counterevidence.

### Edge Cases

- The scout record for AgentDojo (arXiv 2406.13352) lists authors (Andriushchenko, Souly, Dziemian, ...) that belong to
  a different benchmark paper; AgentDojo's resolved authors must be taken from the arXiv/OpenAlex record and the
  correction logged. If the locator and finding do not match the AgentDojo PDF, the candidate is dropped.
- AgentDojo is the benchmark that Progent and CaMeL report on: it is a distinct work, but the note must not present
  AgentDojo, Progent and CaMeL numbers as independent replications.
- Silent Egress, IsolateGPT and EchoLeak were read as arXiv versions: one work, one key (the published DOI), both IDs
  recorded, and the published venue confirmed.
- EchoLeak is a single case study of an exploit; it is contrary (bypass), not a prevalence measure.
- A cached PDF is missing or its sha256 differs: re-fetch lawfully into `docs/pdf`, or drop and log.
- Another agent edits `lit/C10.json` concurrently: implementation waits for "proceed" and edits only C10-R3.
- SC-002 is not met after verification (no qualifying candidate passes): the shortfall is reported as unmet in the
  quickstart Results and the C10 hand-off, never padded with unverified or off-clause links.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every merged candidate MUST have its identity confirmed against OpenAlex and Crossref (or the arXiv
  record): title, authors, year, venue as resolved; scout identity fields that disagree are corrected and logged.
- **FR-002**: Every merged candidate MUST have a lawful open-access full text cached under `docs/pdf` (legacy fallback
  `out/paper-cache`) whose recomputed sha256 equals the recorded value.
- **FR-003**: Every merged candidate's locator MUST be read by this feature's worker; findings are paraphrases of at
  most 2 sentences, quotes under 15 words, numbers matching the text.
- **FR-004**: Merged entries MUST keep all scout fields (corrected identity fields excepted) and add `"revision": 3`,
  `"merged_from": "scout-sys"` and `"music_domain": true|false`.
- **FR-005**: Scout "contrary" candidates MUST go to `contrary` with a `bearing`; "supports" candidates to `links`.
  A candidate whose verified finding limits rather than supports the reason is placed in `contrary` with a `bearing`,
  and the move is logged.
- **FR-006**: Works already present in C10-R3 MUST be skipped and logged.
- **FR-007**: Failed candidates MUST be dropped with the reason in `screening-C10.csv` and `search-log-C10.jsonl`
  (tagged RP-076).
- **FR-008**: Directness MUST follow the round-2 rule (direct = study of LLM applications or agents); round-2 labels of
  counted links are not changed.
- **FR-009**: The C10-R3 `argument_note` MUST be 4 sentences or fewer, cite only counted or newly merged works,
  distinguish tool-call policies from destination allowlists, and concede the strongest counterevidence;
  `argument_note_revision` is incremented.
- **FR-010**: No `no_direct_search` entry is added, because Progent is a counted direct link.
- **FR-011**: Writes MUST be limited to the C10-R3 object of `lit/C10.json`, `lit/search-log-C10.jsonl` and
  `lit/screening-C10.csv`; no git writes, no `.specify/feature.json`, no master artifacts.
- **FR-012**: Merged entries MUST NOT be reported as counted; the feature ends "implemented, awaiting re-review".
- **FR-013**: Each merged link MUST be classed in its `context` as a destination allowlist, a tool/capability
  allowlist, or a data-flow/isolation policy; only a destination-allowlist study may satisfy SC-002. Definitions:
  a destination allowlist restricts the network hosts, domains or URLs the agent may contact; a tool/capability
  allowlist restricts which tools, calls or arguments the agent may use; a data-flow/isolation policy restricts which
  data may move between components, apps or tool results. A mechanism that does several is classed by the restriction
  its evaluated result measures, and the class is written as "Mechanism class: <class>." at the start of `context`.
- **FR-014**: The note MUST report Silent Egress as a single-model ablation and carry its authors' bypass caveats.

### Key Entities

- **Reason C10-R3**: text, revised text, status, links, contrary, note, argument note and its revision.
- **Link / contrary entry**: identity fields, access, locator, finding, entailment, context, limitations, directness,
  counterevidence, cache file and sha256, revision, merged_from, music_domain (contrary adds bearing).
- **Scout candidate**: a proposed entry with `verdict_proposed`.
- **Screening row / search-log line**: the decision trail, including identity corrections.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 5 scout candidates for C10-R3 have a screening decision with a reason.
- **SC-002**: At least 1 counted or newly merged direct link measures a network-destination allowlist for an LLM agent
  (baseline 0), unless the candidate fails verification.
- **SC-003**: 100% of merged entries carry identity, sha256, locator, finding, directness, `music_domain`, revision 3
  and merged_from; 0 merged entries keep an uncorrected identity mismatch.
- **SC-004**: The argument note has at most 4 sentences and names the allowlist-bypass counterevidence.
- **SC-005**: No file outside the three permitted lit files changes during implement.

## Assumptions

- The lead commits; no git writes here. Re-review and integration are the lead's.
- 3 links is a target, not a cap.
- All candidates are non-music (`music_domain: false`) unless the full text shows otherwise.
- Phase B starts only after the lead's "proceed".
- Access limits from `lit/WORKER-BRIEF.md` and the RP brief apply.
