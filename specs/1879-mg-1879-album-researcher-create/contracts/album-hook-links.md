# Contract: album hook links (MG-1879)

`AlbumHookLinkReport albumHookLinks(const std::vector<AlbumSongInput>& songs, const std::vector<AlbumMotifInput>& bible, const AlbumMotifOptions& options = {})`
and `Json albumHookLinksJson(const AlbumHookLinkReport&)` in `midigenesis/analysis/album_hook_links.h`.

1. Songs without a composition are not measured (no hooks, never a target).
2. Hooks per measured song: units of `invariantFingerprint(song, 4, Top)` with at least 2 occurrences at different
   starts; sorted by occurrence count (descending), then first start, then figure; units equal to a bible motif's unit
   are held out (counted, listed with `held_out: true`, not searched); at most 4 searched hooks per song.
3. Hook notes: the notes of the first occurrence (its note ids, in time order).
4. Search: `albumMotifMap(measured songs, {hook})` with the given options. For every other measured song whose cell has
   `wholeUses > 0` and `foundAboveChance`: one link; target place = its first whole-use occurrence (earliest start).
   A hook can link to several songs (one link per target). Links are listed in source album order, then hook order,
   then target album order.
5. JSON: `{"schema":"mg.album.hook_links/1","note":"similarity against chance, not a quality judgement and not a
   finding of copying","songs":[...],"hooks":[...],"held_out":N,"links":[...]}`, sorted keys, byte-identical on rerun.
