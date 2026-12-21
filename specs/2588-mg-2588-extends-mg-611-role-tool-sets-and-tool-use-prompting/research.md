# Research: MG-2588

- **Decision**: check the list in the budget guard. **Rationale**: every request of a role task passes it, also when another loop runner (the durable one) builds the requests. **Alternatives**: only the loop itself (it can't see a runner that builds its own requests).
- **Decision**: compare names, descriptions, input shapes and the strict flag. **Rationale**: a changed description or shape also changes what a model may do.
- **Decision**: take the propose commands from the registration table. **Rationale**: the catalogue is generated from it, so a new command can't be missed.
- **Existing proof kept**: MG-699 `studio toolsafety propose-only`, MG-700 `studio toolsafety inject`, core.r6_studio_catalog_schema (record completeness against the schema), core.role_tool_use (analysis roles can't propose).
