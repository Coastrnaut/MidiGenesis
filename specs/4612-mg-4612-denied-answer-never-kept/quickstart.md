# Quickstart: check MG-4612

1. Release build of the branch in a build slot.
2. `ctest --preset agent-ninja-release -R "response_isolation|provider_factory|claude_cli_provider|pairwise_judge|transcript" -j 8`
3. Expected: the transcripts-on denial cases keep no answer text; the clean case is byte-identical; the layer lists show the new order.
4. Plants in C:/GIT/MidiGenesis-tmp/spec-handover/: planted-4612-old-order.patch and planted-4612-part-text-kept.patch; each turns the
   new isolation-chain case red.
