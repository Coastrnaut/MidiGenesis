# Contract: line clash report (MG-1471)

```text
ClashReport lineClashes(const Composition& song);
std::string lineClashText(const ClashReport& report);
std::string lineFindingKindName(LineFindingKind k);   // "clash" | "unison doubling" | "octave doubling"
```

Pitched parts: role not Drums/Percussion, channel not 9. Pairs from the same part are skipped. Two notes sound together
when `startA < endB && startB < endA` (zero-length notes last one tick).

Text line: `<kind> bar <b> beat <n> (<section> | <A> -> <B>): <partA> <nameA> against <partB> <nameB> (<interval>)`;
last line `clashes: <n>, unison doublings: <u>, octave doublings: <o>`. Namespace `mg::analysis`; mg_core.
