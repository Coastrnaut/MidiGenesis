# MG-3604 implementation plan

Reuse chart expansion and the MIDI signature encoder. Keep archive replay explicitly keyless in parity and corpus readers. Use a temporary single-track view for melody measurements. Preserve the full composition for every other metric and the hard gate. Do not change the registered interval implementation.

Verify with core.chart_expand, the chart analysis, parity and corpus checks, cli.chart_midi_analysis and the product suite. Exercise duplicate names and repeated export separately with the offline fixture.
