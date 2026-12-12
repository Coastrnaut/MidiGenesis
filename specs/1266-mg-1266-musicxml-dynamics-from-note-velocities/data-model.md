# Data Model: dynamics

- Dynamics level: name (ppp..fff), velocity band (inclusive bounds).
- Per part state: last level written (none at start).
- Per voice-1 onset: level = band of max velocity over all its notes (all layers); loudest velocity for `sound`.
- Report: `velocities` item per part, disposition `changed`, detail "velocities of N notes written as M dynamics marks".
