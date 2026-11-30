# Data model: MG-175 Streaming and cancellation

## SseEvent
`event` (name or empty), `data` (data lines joined by LF). Decoder bound: 1 MiB per line/event.

## StreamLimits
`maxTotalBytes` 8 MiB, `maxBlocks` 256, `maxTextBytes` 4 MiB, `maxToolInputBytes` 1 MiB.

## MessageStreamAccumulator state
Waiting -> (message_start) InMessage -> (message_stop, all blocks closed) Complete
any -> (error event | protocol violation | bound) Failed
Blocks: type, text, id, name, partial JSON, open flag, parsed input. Usage: input/output/cache counts,
replaced by message_delta values (cumulative).

## Settings
`providers/claude/stream` (bool, default false). Idle timeout: 30000 ms (ModelManager override for tests).

## Transport additions
`GuardedHttpRequest::onChunk`, `idleTimeoutMs`, `shouldCancel`; `GuardedHttpResult::idleTimedOut`,
`stoppedByReader`, `streamedBytes`.
