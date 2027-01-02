# Contract: the made-from argument (MG-4772)

| Route | Argument | Takes | Wrong use |
|---|---|---|---|
| `change.commit`, `change.stage` | `madeFrom` | token or id | without `score`: `ws.command.param` |
| MCP `song.propose` | `made_from` | token | with a candidate instead of `score`: `mcp.song.propose_input` |
| MCP `mgl.compile_candidate` | `made_from` | token | without `base_revision`: `mcp.compile.target` |
| `studio plan apply` | `--made-from` (`made_from`) | id or token | - |
| `midigenesis_ws album set` | `--made-from` | album token | no album yet: `ws.album.none` |

## Refusal, code `ws.service.stale`

> the score was made on T1 and the song is now at T2, so storing it would undo what changed since. Nothing was changed. Newer notes that it
> does not have: Lead, bars 3-4 (2 notes). Read the song again, make the change on it and name its version.

After the newer notes a score's answer also says, each only when there is something to name: "Notes removed or changed since that it would
bring back: Lead, bar 1 (2 notes)." and "What else it would undo: tempo, chords, locks." (of tempo, metre, key, chords, sections, locks). When
it names nothing at all: "What changed since is not in the notes."

For a plan: "the plan was made on ...", "applying it", and before the last sentence also "The song's plan has changed since: section Chorus,
tempo." The notes are then "Newer notes of the song: ...".

For an album, code `ws.album.stale`:

> the album file was made on A1 and the album is now at A2, so storing it would undo what changed since. Nothing was changed. Changed since:
> title, track outro (added). Read the album again, make the change on it and name its version.

- Each list of names holds at most about 1500 bytes and then ends with "and 12 more".
- The parts that name nothing are left out. When the older version cannot be read: "What changed since could not be read."
- A version that is not found, code `ws.service.revision` (albums `ws.album.token`): "'T1' is not among the last 1000 versions of this
  song's branch main; give the revision token that came with the score. Nothing was changed." For an album: "'A1' is not a version of this album; ..."
- No argument, or a version with the same content: the answer is as without this feature.
