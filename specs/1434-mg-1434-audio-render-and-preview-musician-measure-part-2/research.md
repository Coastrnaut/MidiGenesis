# Research: MG-1434

## R1 Keeping MG-521 intact
- Decision: reconnect is opt-in on the service and turned on only by the recorder while a track is armed.
- Rationale: MG-521's passed test asserts that an unarmed lost device is not reopened; MG-1434 talks about the armed track.
- Alternatives: always reconnect (breaks MG-521); a settings toggle (adds a setting page, out of scope of this part).

## R2 Matching the device
- Decision: compare the disambiguated name list (`devices()`) with the chosen name exactly.
- Rationale: two identical keyboards appear as "Keys A" and "Keys A (2)"; opening the second would map to a different device (fail case).

## R3 Measuring latency
- Decision: delay = service clock (ms since open, the zero of the driver timestamps) when the message is handled on the service thread minus the
  driver timestamp; clamp at 0; median of the last 32; kept per name across reconnects; cleared on choose of another name or off.
- Rationale: WinMM timestamps are ms since midiInStart (S601), the service clock starts at the same moment; the queued hop to the service thread
  is the delay the studio adds. A test clock hook makes it deterministic.
- Alternatives: round-trip loopback measurement (needs an output and a cable: not possible offline).
