# Research: Open a MusicXML score as a song

## R1 XML library

- Decision: an own reader of about 200 lines
- Rationale: the core has no XML library, and the needed part of XML is small
- Alternatives considered: Qt XML (not allowed in the core); a third-party library (a new licence and download)

## R2 Divisions

- Decision: the least common multiple of all parts, at least 480 ticks when it is small
- Rationale: no rounding
- Alternatives considered: a fixed 960
