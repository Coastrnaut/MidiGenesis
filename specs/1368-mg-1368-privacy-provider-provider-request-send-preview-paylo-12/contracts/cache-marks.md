# Contract: cache marks (Claude body)

With cachePrefix and stableContextTurn = n:
- system block: cache_control ephemeral (MG-1330)
- last tool: cache_control ephemeral (MG-1330)
- message n, last content block: cache_control ephemeral (new)
- every message after n: no cache_control

Without cachePrefix: the body is byte-identical to the MG-1330 "off" body.

Test name: `backlog.cap_0082.ac01_mark_stable_song_context_prompt_cach`.
