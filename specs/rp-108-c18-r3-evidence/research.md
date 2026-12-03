# Research: Evidence C18-R3

Phase 0 decisions. Pre-check (2026-12-03, read-only): all scout `cache_sha256` values match files in `docs/pdf/`
(Schweiger -> `epjds2025-playlist-coherence.pdf` 2da0237a...; Vall -> both `vall2019-ijmir-order.pdf` and
`ijmir-s13735-019-00169-8.pdf`, identical hash 5e8407ee...). No new download is expected.

## D1 Identity source
- **Decision**: Crossref for 10.1140/epjds/s13688-025-00531-3 (Schweiger; Parada-Cabaleiro; Schedl; 2025; EPJ Data
  Science 14:24) and 10.1007/s13735-019-00169-8 (Vall; Quadrana; Schedl; Widmer; 2019; IJMIR 8(2):101-113).
- **Rationale**: both are Crossref DOIs; worker brief.

## D2 Bearing and list
- **Decision**: Schweiger into `links` (an order-sensitive coherence statistic with a shuffle baseline is defined and
  measured on real sequences); Vall into `contrary` only (shuffled order did not hurt next-song prediction).
- **Rationale**: bearing decides the list; scout-theory itself proposed Vall as contrary.

## D3 Two-scout work (Vall et al.)
- **Decision**: keep the scout-contra entry, add `"merged_from": "scout-contra"`, `"also_offered_by": "scout-theory"`;
  copy the scout-theory page-level locator (Sec 6.3, pp. 108-111) into the kept entry if the pages check out.
- **Rationale**: the scout-contra entry carries the fuller field set (bearing, limitations, rebuttal hint).

## D4 Directness and music_domain
- **Decision**: Schweiger "indirect" (user playlists, audio features); Vall "indirect" (playlists, next-song
  prediction); both `music_domain: true`.
- **Rationale**: C18 lead definition; consistency with the reviewer's "indirect" for Bittner et al.

## D5 Argument note
- **Decision**: minimal edit to the reviewed note: add Schweiger et al. as a checkable order statistic with a shuffle
  baseline; concede Vall et al. (order carried little next-song information in playlists) with the arc-shape
  disagreement and the missing consecutive-track contrast effect; keep the conclusion (user-chosen settings, not a
  validated template); <= 4 sentences.
- **Rationale**: round-2 verdict "sound"; the strongest counterevidence must be named.

## D6 Existing-state anomalies (report only)
- **Decision**: do not relabel Bittner ("direct" in `lit/C18.json`, "indirect" in the matrix) or deduplicate the two
  Neto et al. 2025 contrary entries; report both to the lead.
- **Rationale**: review labels win and are lead-owned; reviewed entries are not rewritten by this feature.

## D7 Concurrency on `lit/C18.json`
- **Decision**: Phase B only after "proceed"; reload before each edit; change only C18-R3 keys.
