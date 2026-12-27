# Contract: what the studio says before a network mode was chosen

| Place | Text |
|---|---|
| Models panel, list `networkMode` (shown text and description) | "Not chosen yet" |
| Models panel, sentence above the list | "Until you choose a mode, no AI provider except Claude Code is contacted. Remote providers must be HTTPS hosts you add here; nothing is contacted until you start a request." |
| Note `networkModeUnchosen` | unchanged (MG-4110) |
| Reason, local model | "no network mode was chosen yet; choose Local only in the Models panel" |
| Reason, Claude API | "no network mode was chosen yet; choose a network mode first" |
| Status of the local address | "Endpoint accepted (loopback). Not contacted: no network mode was chosen yet." |
| Refusal of an address, `net.offline` | "the network mode is Offline or was not chosen yet; choose a network mode in the Models panel" |
| Refusal, `connect.network_mode` | "the network mode is Offline or was not chosen yet, and no other mode was agreed to; nothing was changed" |
| Send window, `cliPreviewNetworkMode` | unchanged (MG-4110) |

With a chosen **Offline** the reasons and the status are as before.

Merging with MG-4379: its texts for a lost mode come first (`modeLost`), then the texts above. The list is Offline for a lost mode because
`networkModeStored` answers yes there.
