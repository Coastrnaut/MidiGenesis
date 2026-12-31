# Research: MG-5371

## Where the field is added

- Decision: in the server, when it sends the answer, and in the listing.
- Rationale: the studio's role requests call the same tools without the server and send the answers to an AI. A field added by the tools or by the registry would change those requests, which MG-5371 rules out.
- Alternatives considered: the field in each tool's own schema and answer (about 60 places, and it reaches the role requests); a wrapper around the registry (a second registry to keep equal).

## Which tools

- Decision: a list by name in the program, compared by a test with the kept list, which gives a place in the answer for every yes and a reason for every no that looks doubtful.
- Rationale: the free-text list of MG-1154 names every place without a fixed set of values, also the program's own notes and descriptions (metrics, engines, recipes). Those aren't text from a song, so the list can't be used alone.
- Alternatives considered: looking into each answer for names of the song. The field would come and go, and its description couldn't say "always".

## The song server of the studio

- `midigenesis_ws_mcp` uses the same server and offers the same tools and its own song tools (`song.*`). Its answers get the field in the same way, so that a missing field means the same there. Its `song.*` tools are in the kept list.

## Error answers

- An error is sent as text without fields (`src/mcp/protocol/server.cpp`), as the protocol's schema rule wants it. It stays so.
