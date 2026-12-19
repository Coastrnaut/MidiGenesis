# Data Model: Comp parts from several draft takes

- **TakeComp** (session only): target branch record, start snapshot (head and token), takes (branch name and snapshot),
  comp (song), picks (list), auditioned key (optional), edited flag.
- **CompPick**: take index, track id, startBar (0-based), bars (1..1024).
- States: started -> (pick | edit)* -> auditioned(key) -> accepted (one version). An edit or pick after an audition makes
  the key differ, so accept is refused until the next audition.
