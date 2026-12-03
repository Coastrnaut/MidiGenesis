# Research decisions: RP-061 (C06-R4)

## D1 Verification order
- **Decision**: as RP-058 D1; ACM records via Crossref; PDFs only from open-access ACM or author copies.

## D2 Placement
- **Decision**: `links`: McAleese et al. (trained critic separate from the code writer caught more inserted bugs than
  human reviewers), Ferdowsi et al. (executed runtime values avoided wrong accepts and rejects seen with reading
  alone). `contrary`: Shankar et al. (LLM graders unreliable; criteria drift).
- **Alternatives**: Shankar as support for "checks must themselves be validated" (rejected: it limits, not supports,
  the reason as worded).

## D3 Directness
- **Decision**: all indirect (no music); Huang et al.'s round-1 "direct" label flagged, not edited.

## D4 Strongest counterevidence
- **Decision**: Kamoi et al. (oracle information often unrealistic) remains strongest; the note answers it with
  realistic independent checks (execution, separate critic) and concedes that MidiGenesis checks need validity
  evidence (C13).

## D5 No-direct trail
- **Decision**: >= 6 queries over >= 2 sources: "music generation external verifier LLM", "symbolic music constraint
  checker feedback LLM", "music theory rule checker generation feedback", "LLM music evaluation automatic critic",
  "MIDI validation feedback language model", one chaining step from Huang et al. citing works with music terms.

## D6 Argument note
- **Decision**: <= 4 sentences: (1) intrinsic review misses or causes regressions, independent checks catch them
  (Huang; Stechly; Kamoi); (2) separate critics and execution checks add detection in other settings (McAleese;
  Ferdowsi, pending re-review); (3) counterevidence: oracle unrealism (Kamoi) and unreliable LLM graders (Shankar)
  conceded; (4) Self-Debug's non-execution gains show the difference is one of degree.
