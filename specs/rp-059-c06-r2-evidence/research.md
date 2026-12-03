# Research decisions: RP-059 (C06-R2)

## D1 Verification order
- **Decision**: as RP-058 D1 (identity → PDF sha256 → own locator read → merge).

## D2 Identifier resolution for 2026 records
- **Decision**: try Crossref for the DOI as given; if 404, look up the title in OpenAlex and the ACL Anthology; record
  the identifier that resolves (and keep the scout's in `scout_work_key` if it differs). If none matches title and
  authors, drop.
- **Rationale**: the scout DOIs `10.18653/2026.emnlp-main.*` lack the usual `v1` segment.
- **Alternatives**: drop on first failure (rejected: likely a formatting slip, not a fabricated work).

## D3 Repository-origin check for MusiChat
- **Decision**: check authors, affiliations and any code link against this project; if it is MidiGenesis or derived
  from it, exclude (not literature).

## D4 Directness
- **Decision**: MusiChat direct only if its locator (Sec 3.3, Fig. 6, Table 1) reports a measured preservation result
  for edits vs regeneration on symbolic music; Louie et al. direct only if a coded or measured observation about
  bounded vs whole-score regeneration is reported, else indirect. All others indirect; scout label kept in
  `scout_directness`.

## D5 Merge selection
- **Decision**: merge verified candidates that are direct or add a new method: measured over-editing (minimal
  edits), edit-level precision (PDB), intent preservation with targeted edits (RARR), correct-to-incorrect rate under
  repeated revision (Snell et al.). Exclude as redundant only if two candidates measure the same thing in the same
  way.

## D6 Snell et al.
- **Decision**: one `links` entry supporting the first half (repeated unrestricted revision turned about 38% of
  correct answers incorrect); scout-contra bearing in `counterevidence`; `merged_from: ["scout-llm","scout-contra"]`.

## D7 No-direct trail (only if no music link survives)
- **Decision**: >= 6 queries over >= 2 sources: "symbolic music editing preserve", "music co-creation partial
  regeneration", "LLM music editing localized", "MIDI infilling preserve context", "music inpainting user control",
  one chaining step from Louie et al.

## D8 Argument note
- **Decision**: <= 4 sentences: damage from unrestricted revision (Huang; Snell); fewer losses with confined edits
  (Tyen; Liu; minimal-edits/PDB; music evidence if merged); concession that confinement helps only with a correct
  location and that iterative regeneration can still raise pass rates (PDB); MidiGenesis locations come from
  deterministic checks.
