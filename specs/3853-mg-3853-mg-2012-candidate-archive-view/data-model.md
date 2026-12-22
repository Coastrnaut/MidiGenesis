# Data model: candidate archive view (MG-3853)

## ArchiveViewRow (Qt-free, in candidate_archive.h)
- `recordHash` (string), `kept` (bool)
- `place` (int, 1-based; members only, 0 for left-out)
- `branch`, `revision` (members: the draft branch and its head; left-out: empty)
- `highest` (optional double; members: largest similarity to another member; absent with one member)
- `reason` ("similar" | "not_draft" | "content"; left-out only), `likePlace` (int; similar only), `similarity` (double;
  similar only)
- `text` (string): the whole row in words, e.g. "place 2, kept, branch draft/..., version ..., highest similarity to
  another member 0.412" or "left out (similar): too like place 1 (similarity 1.000)" / "left out (not_draft): not a
  draft branch" / "left out (content): its branch no longer holds the record's version".
- Order: input order of the record hashes (members and left-out interleaved as chosen).

## openArchiveMember(service, archive, recordHash) -> Snapshot
- Errors: `archive.member` (not a member), `archive.moved` (the branch head is not the member's revision or content
  hash), ws.service.* from opening the branch. Reads only.
