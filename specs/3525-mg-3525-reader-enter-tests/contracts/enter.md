# Contract: the check for Enter

`enterRuns(view, key, ran)`: gives the view the keyboard focus, presses the key once, handles waiting events and returns what `ran()` says. It
returns false when the view cannot take the focus or `ran()` was true before the key.
