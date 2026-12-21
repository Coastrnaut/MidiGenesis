# Contract: cut point when the transport changes owner (MG-2549)

1. `TransportService::claimAndLoad(newOwner, ...)` with another owner holding the transport: the service reads the
   player's position and play state into the transport state, then stops the player. The previous owner's "stopped"
   (if it was playing or paused) and "preempted" log entries carry that position (the cut point) and
   `releaseTail = position > contentEnd`.
2. The new owner's snapshot: owner = new owner, position 0, state stopped, contentEnd from its composition.
3. A claim refused before loading (bad owner, empty) changes nothing; a reclaim of current material logs nothing.
4. Documented in docs/guides/professional.md (Transport): "the part that had the transport stops where its playhead
   is, also inside the release tail after its last note; the tail is not played out".
