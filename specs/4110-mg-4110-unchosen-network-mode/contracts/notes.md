# Contract: the two notes and the refusal (MG-4110)

- Models panel, object name `networkModeUnchosen`, visible only while no mode is stored:
  "No network mode was chosen yet. Claude Code still goes online until you choose one in this list; the other AI providers
  stay offline."
- Claude Code send preview, object name `cliPreviewNetworkMode`, present only while no mode is stored:
  "No network mode was chosen in Models > Network mode, so this send goes online. Choose Offline (no network) there to stop
  Claude Code sends."
- MG-4104's `net.offline` refusal loses its last clause "(changing a host or LAN server there also stores the mode shown)",
  which this feature makes untrue; the rest is unchanged: "networking is off (offline mode), so Claude Code was not started
  and nothing was sent; to use it again choose Local only or Approved remote in Models > Network mode".
- All three use the same names as the panel: "Models > Network mode" and the entry "Offline (no network)".
