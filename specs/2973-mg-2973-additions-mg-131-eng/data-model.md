# Data model: MG-2973

- Batch item (`midigenesis.batch` items[]): name, preset, seed, form, guardPadBass, **av** (only JSON true asks;
  anything else = absent).
- AvOptions: audio, failAfterFile (test hook), **delayFramesForTest** (int, default 0; test hook; negative treated as 0).
- Refusal line in the batch: `item '<name>' av package failed: [<code>] <message>`.
