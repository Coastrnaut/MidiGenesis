# Research: The frozen checks Q1-Q8 score a planted song file

## Source of the rules

- **Decision**: copy `### 6.1 Q1-Q8 as frozen` and the 8-bar onset rule of section 4 from
  `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.9.md` at commit b8eba8be91.
- **Rationale**: it is the text the acceptance names. Q5 refers to the onset rule, so that rule belongs with it.
- **Alternatives considered**: a paraphrase with a link. Rejected: the acceptance forbids it.

## Two implementations

- **Decision**: the first walks the events of the MG-1037 reader tick by tick. The second reads bytes itself, collects starts and
  ends per pitch and pairs the lists.
- **Rationale**: different reading and different pairing, so that a coding mistake is unlikely in both.
- **Alternatives considered**: the product's MIDI reader as one of them. Rejected: the design asks for independence from it.

## Planted songs

- **Decision**: built in code from one good song and one change each, with the eight verdicts as text beside the change.
- **Rationale**: a reader sees the change and the expected answer in one line.
- **Alternatives considered**: committed MIDI files. Rejected: a reader cannot see what is wrong in them.

## Research's ruling on Q3, Q6 and Q8

- **Decision**: follow `docs/lab/research-review-audit/agents-1210b/b105/part-1-v7.1-q3-q6-ruling.md` at commit
  0786b94713e4c8cfe43e1d1f94cb625c5af3becd (branch research/paper). The frozen text stays word for word; PROTOCOL.md says which
  readings come from the ruling.
- **Rationale**: the product writes a title, the key and section markers on the conductor track. Read literally, the frozen text
  gives every exported song 0.
- **Alternatives considered**: the literal reading, used before the ruling. Replaced by it.

## A song exported by the product

- **Decision**: a CMake script runs `studio export` and scores the file as a song folder. The two programs share only the file.
- **Rationale**: planted songs come from the author of the checker; only a real export shows that the readings fit the product.
- **Alternatives considered**: a committed export. Rejected: it would not follow a change of the exporter.
