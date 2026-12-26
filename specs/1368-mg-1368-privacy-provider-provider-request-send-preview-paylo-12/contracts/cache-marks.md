# Contract: cache marks (Claude body)

With cachePrefix and stableContextTurn = n:
- system block: cache_control ephemeral (MG-1330)
- last tool: cache_control ephemeral (MG-1330)
- message n, last content block: cache_control ephemeral (new)
- every message after n: no cache_control

The tool loop sets n itself only with `ToolLoopOptions::cacheSongContext` (off by default). No product caller sets it: the
Models panel and docs/guides/privacy-security.md say that the provider keeps the instructions and the tools, and new wording
needs the owner's yes. Until then the product's bodies carry the two MG-1330 marks only.

Without cachePrefix: the body is byte-identical to the MG-1330 "off" body.

Test name: `backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach`.
