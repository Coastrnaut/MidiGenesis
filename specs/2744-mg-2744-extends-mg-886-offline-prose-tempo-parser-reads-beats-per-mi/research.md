# Research: A stated tempo is read, and a default tempo is announced

- **Decision**: record the fix as it stands; build nothing. **Rationale**: the test of the red phase (e0ccb5c0bd) is on main
  and passes, and the old reader is kept in the same test as the comparison (9 of 30). **Alternative**: a second test for
  this id; it would repeat the first.
- **Decision**: no fault is planted. **Rationale**: decision 494, outside the five risk areas; going back to the passed
  state of MG-886 would remove nothing that AC-1 asks for. **Alternative**: build with the old reader; the test already
  shows that it reads 9 of 30.
