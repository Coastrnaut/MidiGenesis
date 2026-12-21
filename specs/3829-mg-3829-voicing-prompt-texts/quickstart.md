# Quickstart: MG-3829

```
ctest --preset agent-ninja-release -R "^core\.prompt_voicing_text$"
```

Expected: `prompt_voicing_text_check: OK`. The test reads the texts and sends nothing.

By hand: `midigenesis mgl examples` prints the reference; its rule about HARMONY items says that VOICING shapes the chords.

## Changed hashes

Every older text keeps its hash; the new version stands beside it.

| text | older version and sha256 | new version and sha256 |
|---|---|---|
| plan.system | 2 `675f49586b41180f7045c757a2bd396bf7a7811419ded0674bbf8f9b69c7ae17` | 4 `ff052e1201393263bfb6dc5efb8709c3c44d142e9b847bb82c1a61ff4b47ba22` |
| plan.system | 3 `d8d71f15eed309a9f54149f6ab36262041650dc05dc328abed695b501c7c76e3` | 5 `9d4c3d4ac8d073120e21a807b9c27827a4be31863a49813f88ebad5e3f9cc40e` |
| songwriter.guide | 1 `e7b3109021899f937ef478b51b9ae3120f02bba8c1d7f8647d6f9acbc3e04151` | 2 `9c0a21129326046efc85f800d08cea1f811cbcefdda9e8ee62759b6fbe68e790` |
| mgl.reference.songwriting | 1 `3037ce480695aaa82e712dee5f4fe6e1a759d290652fe4229d6814e88d3ee552` | 2 `84e5081c3767b8ee93e88745b578c69e7c3684a41032d3792e75e74de9f58eb6` |
| songwriter.role.form_specialist | 1 `e306f70ab2a002452913d79077deee5a6098cb72c4b077d421c8eeac737d734e` | 2 `f8b8a1e0831dc66a3e8c6f062bb175c829ee608b2b36c2a33af5415813dce0f9` |

The MGL reference is a living text without versions; its hash also changes because it states schema revision 10 of MG-3812.

| MGL reference | before | now |
|---|---|---|
| standard (plan prompt versions 1, 2, 3, 5, 6; `midigenesis mgl examples`; MCP guide) | `0754d6c2b61fcc17e33ab0293bfecca5a1f11c7388b01a9a018c877e38d37dce` | `fa8d3bb754673c326373dd06a386cfddd15bdeed1383cbd42e626d2ac6b0fda4` |
| lint-clean (versions 4 and 7) | `5fa423172e4aa064cc4fbe2a51f348aa4bab0f9e3b37634c85137211bbada8be` | `4cebaa33a049cfa38f1d740e4ff8f909472e1479aff5c28df2dcfd4b5cf8a78f` |

## Fail check

Done 2026-12-21. Each fault was put into the code, `core.prompt_voicing_text` failed, and the code was restored.

| Fault | What the test said |
|---|---|
| the old sentence back in the new versions of the registered texts | names plan.system v5, songwriter.guide v2, mgl.reference.songwriting v2, songwriter.role.form_specialist v2 and plan prompt version 5 (which holds plan.system v4): "still says ..." |
| the old sentence back in the MGL reference | "the MGL reference still says: VOICING changes no note ..." |
| one word of an older registered text changed | `FAIL findPrompt(c.id, c.older)->hash() == c.olderHash` |
