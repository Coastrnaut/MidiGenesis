# Data Model: MG-3749

Exit code table (product-facing): 0 ok; 2 bad argument (unknown option, missing option, bad value, unknown lane, section, dialect or weights profile); 3 file not readable or not writable (also an existing output that must not be replaced); 4 input file not understood; 5 refused by a rule; 6 export or write failed; 7 unknown verdict (`chart check`).

Bad-argument refusal codes (mapped to 2): chart.extract.request, chart.extract.lane, chart.extract.policy, chart.extract.section, chart.replace.lane, chart.lock.lane, chart.lock.selector.
