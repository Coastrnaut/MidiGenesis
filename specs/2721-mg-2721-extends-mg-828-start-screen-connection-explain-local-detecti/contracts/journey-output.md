# Contract: rp178_journey_check output
Normal: 7 `step <name>: ok` lines then `rp178_journey_check: OK`; every provider is scripted (the network isn't watched). Plant mode: the named step fails,
no earlier step fails, then `rp178_journey_check plant <P>: OK`. Missing executable: `step validate: FAIL missing ...`,
exit 1 (never OK).
