# Contract: import.channel_instrument_change

CLI (`midigenesis_ws import FILE.mid --into DIR`), stderr warning line, one per change:

    import.channel_instrument_change at track <N> tick <T>: value instrument <old> -> <new>; channel <C> changes instrument; its notes stay in one part

`--json`: the same text in the warnings array. Exit code unchanged (0). docs/cli/README.md table gains the row.
