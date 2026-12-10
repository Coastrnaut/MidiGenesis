# Data model: MG-1101

ToolLoopOptions.finalTurnWithoutTools: bool, default false.
ToolLoopResult.limitReached: bool; finalTurn: None | Answered | Invalid | Refused | NotSent (option off at the limit);
finalTurnReason: "" | tool_call | truncated | malformed | refusal | <provider failure code>.
State: loop -> limit -> (option off: tool.loop_limit) | (journal refuses: Refused) | send -> Answered | Invalid.
