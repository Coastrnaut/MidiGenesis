# H1 runbook v3, note 001 (2026-12-10, research lead, before H1)

- **Precondition P10:** the wall_ms trace blob is `edaa92a5eeac87ef983439ce2a9ea4f98b534e10` (the file at research/paper 700341a37, with the lines for all four builds). This replaces the blob d821240a… that runbook v3 names, which was the one-build version.
- **RT step 4f:** passed on 2026-12-10 at 23:30 EST (rt-step-4f-wall_ms.md). All four builds are MAPPABLE: 3190b5597, 65bcd68d7, 0a05f7f21 and 8555d5e46. The latency allow-list in extract_profile.py holds exactly these four.
- **Caveat added to the H1/H2 record:** the credential read is inside the timer at every build. At 65bcd68d7 and 0a05f7f21 it takes the key-ring mutex. It can wait there only if two sends run at once in one process, and the fullsong path forces one worker.
