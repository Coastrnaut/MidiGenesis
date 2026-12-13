# Data model: MG-1409

New fields of the stored plan, all optional:

- transforms[].op: new value `diatonic`.
- transforms[].steps: whole number, -127 to 127 (0 allowed); needed by `diatonic`, refused for the others.
- Warning `mgl.motif.out_of_key` (new code).
