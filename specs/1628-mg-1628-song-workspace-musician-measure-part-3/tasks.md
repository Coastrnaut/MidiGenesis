# Tasks: MG-1628 each phrase names the roles that produced it

**CTest regex**: `^backlog\.cap_0227\.ac03_phrase_links_source_roles$`
**Area regex**: `^(backlog\.cap_0227|backlog\.mg_3048|backlog\.mg_2802|backlog\.mg_3039|backlog\.mg_2992|cli\.)`
(backlog.mg_3048.ac01_lineage_in_export compares the exported record with the studio's; both gain `authors`)

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-repeat-role`: a role is added for every step -> "melody" appears twice.
- `planted-last-touch-order`: roles ordered newest first -> order check fails.
- `planted-import-as-person`: the import author counts as a person -> imported phrase says person.
- `planted-no-check`: `verifyPhraseLineage` skips the roles check -> the planted false role list is accepted.

## Phase 1: Setup

- [x] T001 Merge main into the slot branch; build Release with the build token

## Phase 2: User Story 1 - See which roles made a phrase (P1)

**Independent test**: history with versions by roles "melody", "arranger", "melody" again and a person on bars 3-4 of
one track; record roles ["melody", "arranger"], person true.

- [x] T002 [US1] include/midigenesis/workspace/phrase_lineage.h: add `struct PhraseAuthors { std::vector<std::string> roles;
  bool person = false, imported = false, system = false; bool operator==(const PhraseAuthors&) const = default; }`, the
  field `PhraseAuthors authors;` in `PhraseLineage`, and `PhraseAuthors phraseAuthorsOf(const std::vector<LineageStep>& steps);`
  (comment: roles once each in first-touch order; import = authorType "user" with author "import")
- [x] T003 [US1] src/workspace/phrase_lineage.cpp: implement `phraseAuthorsOf`; set `record.authors` at the end of
  `phraseLineage`; in `phraseLineageJson` (197-230) add `"authors": {"roles", "person", "import", "system"}`; in
  `verifyPhraseLineage` (163-195) after the steps comparison: `if (record.authors != phraseAuthorsOf(record.steps))
  return Status::fail("lineage.roles", "the roles are not the ones of the listed versions")`
- [x] T004 [US1] tests/cli/studio/reports/song_lineage_check.cpp: new mode `roles` (header comment "MG-1628
  backlog.cap_0227.ac03_phrase_links_source_roles"): `Song` with two parts; agent commits on bars 3-4 of the bass by
  `ws::Actor::agent("melody")`, `"arranger"`, `"melody"` (ChangeKind::AgentPatch, as in `lineage()` lines 62-73), then a
  person's `song.edit`; `studio song lineage --track <bass> --bars 3-4` result `authors.roles == ["melody","arranger"]`,
  `person == true`, `import == false`; a person-only phrase (bars 9-10) has `roles == []`; a phrase changed only through
  `ws::reimportMidi(svc, path, "main", ws::Actor::user())` (include/midigenesis/workspace/midi_reimport.h:36; the version's
  author is "import") has `import == true, person == false`; an open record (one version damaged with
  `store->corruptBlobForTest`, as in `lineage()` lines 198-207, an agent "melody" version newer than the damaged one) names
  only "melody"; `verifyPhraseLineage` refuses a record with `authors.roles`
  reversed (code lineage.roles); usage line and dispatch updated
- [x] T005 [US1] tests/cli/studio/reports/reports.cmake after line 28: `mg_reports_test(backlog.cap_0227.ac03_phrase_links_source_roles
  song_lineage_check roles)`

## Phase 3: Split for the studio window slot (not built here)

- [x] T006 [US1] (split) the studio's lineage view, if it lists record fields by hand: one line "Made by: <roles>; edited
  by a person / imported" from `authors`

## Phase 4: Polish

- [x] T007 (decision 494: planted runs not made) Run the CTest regex and the area regex through the test token; apply each planted fault, confirm failure, revert
- [x] T008 Report

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T007 -> T008. T006 waits on T003.

## Strategy

About 1 h. Qt-free core; offline; no provider calls (the test's ProviderRef is a label); no spend or metric rows. Song
kinds: workspace songs.
