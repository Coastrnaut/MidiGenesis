# Research: MG-4126

- Decision: keep the roll's active track inside the shell's hand-over. Rationale: one place serves every caller; the timelines that read
  the shell's model see the person's track too. Alternatives: the Track manager hands over colours and visibility only (more code,
  touches the panel's contract); a guard inside LayeredRollEditor::setLayers (would also override a restored view's own choice).
- Decision: rely on TrackLayerModel::setActive refusing deleted or hidden tracks. Rationale: the model's own next-visible rule then picks
  another track (FR-003) with no new rule.
