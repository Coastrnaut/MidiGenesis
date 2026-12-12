# Contract: shared file-name rule (MG-1093b)

## Device-name rule (core)

`isReservedDeviceName(component)` -> true for the FR-001 set (spec), false otherwise. Pure, no I/O.

## Whole-character cut (core)

`cutUtf8(text, maxBytes)` -> the longest prefix of at most `maxBytes` bytes that ends at a whole UTF-8 character.

## Export name rule (`exporter::safeFileName`, unchanged signature)

1. Each byte below 0x20, 0x7F, a byte not part of a valid UTF-8 sequence, and `< > : " / \ | ? *` becomes `_`.
2. `..` removed; `_` runs collapsed; leading and trailing `_ . space` removed (unchanged).
3. Cut with `cutUtf8(s, 100)`; trailing `_ . space` removed again.
4. Empty -> `untitled`; a device name -> `_` prefix.

Guarantee: `ws::validateArchiveEntryName(safeFileName(x))` succeeds for every `x`.

## Import name rule (`ws::validateArchiveEntryName`, unchanged signature)

A component that is a device name under the shared rule -> `ws.archive.path` "uses a reserved device name".

## Containment (`mg::isInsideDir`, unchanged signature)

Outside when a component of the target below the folder is a link whose chain (at most 40 hops) ends at a missing path;
otherwise unchanged.
