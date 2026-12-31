# Contract: a look for a local model and the network mode

| Stored network mode | Look from the AI settings page |
|---|---|
| Offline | refused, 0 requests, no key read |
| lost or unreadable | as Offline |
| Local only, online | as before |
| never chosen | as before |

- The order of the checks: may this look run at all (MG-589), Offline, "ask before contacting model servers on this computer", then the ports.
- The mode is read before the look and before each request. A request that is under way when Offline is chosen is stopped by the transport.
- What the page says (new words, W9 and W10 in the owner's word list):
  - refused: "The network mode is Offline, so nothing was contacted. To look for a local model, choose another mode in Models > Network mode, then press
    Detect."
  - lost mode: "Nothing was contacted: " and today's sentence about a network mode that can't be read.
  - stopped: "The network mode is now Offline, so the look for a local model was stopped."
- The tooltip of Offline (W11): "The studio sends nothing, and work that is already running in it is stopped. Only Connect AI and Compose with AI can
  still look for a model on this computer, and they ask you first." The sentence about the song batch after it stays.
