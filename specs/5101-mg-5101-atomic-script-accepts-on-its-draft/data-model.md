# Data model: MG-5101

Nothing new is stored. In memory, for one atomic script: the draft, the target and the decisions in their order (kind, proposal, reason).

State of a proposal: waiting -> (decided in the script, in memory only) -> accepted or rejected when the script has ended well; waiting when it hasn't.
