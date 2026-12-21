# Research: MG-1161

- **Decision**: read by building the record again and comparing the text. **Rationale**: one canonical form, unknown
  fields and wrong order are all refused by one rule. **Alternative**: a list of allowed fields per level; longer and
  easy to leave behind.
- **Decision**: a sha256 of the body inside the record. **Rationale**: a changed value is noticed even when the text
  still parses. The sha256 finds damage; it does not prove who wrote the record.
- **Decision**: each receipt names the bible by sha256. **Rationale**: songs made under an older bible are noticed.
- **Decision**: the motif result uses the existing album motif search (MG-630). **Alternative**: a new search; rejected.
