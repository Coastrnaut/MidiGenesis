# Data model: `mg.album.stage/2`

As version 1 ([data model of MG-1161](../1161-mg-1161-album-stage-contract/data-model.md)), and:

- `songs[].declared.title`: the title in the album.
- `songs[].realised.title`: the title stored in the song.
- `songs[].realised.hooks`: 0 to 4 fingerprints (64 hex digits), most stated first, then earliest.
- `seams[].key_outcome`: `holds`, `violated`, `undeclared` (no relation, or `free`) or `missing` (a song without a version).

`key_outcome` is computed from `seams[].key`, the last entry of `keys` of the first song and the first entry of `keys` of the next.
