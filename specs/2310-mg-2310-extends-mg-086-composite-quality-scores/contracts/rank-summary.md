# Contract: lab rank summary with --weight-profile (MG-2310)

After every existing summary line (profile disclosure, weights, previous-order lines), in candidate order:

    warning: <id> records GENRE <g>, but the weight profile is "<p>" (its weights may not fit this genre)

then, when at least one warning was given:

    <n> of <m> candidates record a GENRE other than the profile's

No other field changes; exit status unchanged; without --weight-profile no summary is emitted (as before).
