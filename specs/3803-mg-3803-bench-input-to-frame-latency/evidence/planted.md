# Planted fault, 2026-12-21 13:45 EST

A temporary build, never committed, in which the bench writes the paint time as input to frame. The test failed:

`input frame check: wait 0 ms: idle/press: input to frame (0.763 ms) is not longer than paint (0.763 ms)`

In every normal run five planted reports are refused too: paint, no spread, wrong target reading, audio in a row, and time
outside paint shorter than the known wait.
