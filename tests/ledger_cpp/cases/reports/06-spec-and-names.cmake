# Missing and empty spec paths; non-ASCII and astral names; a name with a pipe.
string(JSON doc SET "${doc}" features 713 spec_path [=["specs/does-not-exist/spec.md"]=])
string(JSON doc SET "${doc}" features 714 spec_path [=[""]=])
string(JSON doc SET "${doc}" features 715 name [=["Ünïcode — name ✓ 🎵 | piped"]=])
