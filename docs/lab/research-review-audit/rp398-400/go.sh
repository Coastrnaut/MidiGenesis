#!/bin/sh
# usage: sh go.sh once|losses|foreign|ids [short]   (log beside the work folder)
here=$(cd "$(dirname "$0")" && pwd -W)
python -I -u -X utf8 -c "import sys,runpy; sys.argv=['x','$2']; sys.path.insert(0,r'$here'); runpy.run_path(r'$here/$1.py', run_name='__main__')" > "C:/GIT/MidiGenesis-tmp/research-r/chk-r79/$1.log" 2>&1
