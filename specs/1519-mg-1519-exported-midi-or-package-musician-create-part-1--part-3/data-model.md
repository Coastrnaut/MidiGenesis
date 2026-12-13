# Data model: MG-1519

New fields of the stored plan, all optional:

- sections[].velocity: whole number 1 to 127, the value in the first bar.
- sections[].velocity_to: the value in the last bar; needs `velocity`; unset = the same value.
