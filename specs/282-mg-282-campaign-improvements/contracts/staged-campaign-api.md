# Contract: staged campaign API (mg::evo)

- `Json stagedCampaignToJson(cfg)`, `Result<StagedCampaignConfig> stagedCampaignFromJson(j)`, `Status validateStagedCampaign(cfg)`, `std::string stagedCampaignSha256(cfg)`.
- `Result<StagedCheckpoint> loadStagedCheckpoint(dir)` — `campaign.no_checkpoint`, `campaign.checkpoint_corrupt`, `campaign.lineage_broken`.
- `Result<StagedReport> runStagedCampaign(cfg, dir, opt)`, `Result<StagedReport> resumeStagedCampaign(dir, opt)` — options: cancel flag, maxStages, onStage callback.
- `Result<FinalistManifest> exportFinalists(dir, k)` — `campaign.bad_config`, `campaign.no_finalists`, `campaign.artifact_mismatch`.
