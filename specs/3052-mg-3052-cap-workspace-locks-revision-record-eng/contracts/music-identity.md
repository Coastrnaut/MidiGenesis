# Contract: music identity (MG-3052)

```text
// include/midigenesis/workspace/music_identity.h (mg_core, no Qt)
std::string musicIdentity(const Composition& score);
bool cosmeticOnly(const RevisionRecord& child, const Composition& childScore,
                  const RevisionRecord& parent, const Composition& parentScore);
```

`studio revision show` adds, after `score_hash`: `"music_identity": "<64 hex>"`, `"cosmetic_only": true|false`. Every
existing field and its value is unchanged. Nothing is stored.
