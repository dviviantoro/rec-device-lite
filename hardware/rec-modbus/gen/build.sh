#!/bin/sh
# Rebuild everything from design.py: schematic, checks, board, factory files.  macOS with KiCad 10.
set -e
cd "$(dirname "$0")"
KICAD=/Applications/KiCad/KiCad.app/Contents
PY=$KICAD/Frameworks/Python.framework/Versions/Current/bin/python3
K=$KICAD/MacOS/kicad-cli
quiet() { grep -v "assert\|wxApp" || true; }
OUT=..
mkdir -p ../work

# KiCad only reads the project's own symbol library when a project file is present
[ -f $OUT/rec-modbus.kicad_pro ] || echo '{"meta":{"filename":"rec-modbus.kicad_pro","version":3}}' > $OUT/rec-modbus.kicad_pro

echo "== schematic"
python3 schematic.py $OUT
$K sch erc --severity-all --exit-code-violations -o ../work/erc.rpt $OUT/rec-modbus.kicad_sch 2>/dev/null
$K sch export netlist --format kicadsexpr -o ../work/netlist.net $OUT/rec-modbus.kicad_sch >/dev/null 2>&1
python3 netcmp.py ../work/netlist.net

echo "== board"
$PY board.py ../work/stage1.kicad_pcb 2>&1 | quiet
$PY route.py ../work/stage1.kicad_pcb ../work/stage2.kicad_pcb 2>&1 | quiet
$PY finish.py ../work/stage2.kicad_pcb $OUT/rec-modbus.kicad_pcb 2>&1 | quiet
$K pcb drc --schematic-parity --severity-error --severity-warning --format json -o ../work/drc.json $OUT/rec-modbus.kicad_pcb >/dev/null 2>&1
python3 drcsum.py ../work/drc.json 30
python3 - <<'PYEOF'
import json, sys
r = json.load(open("../work/drc.json"))
sys.exit(sum(len(r.get(k, [])) for k in ("violations", "unconnected_items", "schematic_parity")) and "DRC is not clean")
PYEOF

echo "== factory files"
$PY export.py 2>&1 | quiet
if [ -d cache ]; then $PY cplcheck.py 2>&1 | quiet
else echo "placement check skipped: run 'python3 parts_check.py' once to download the JLCPCB footprints"; fi
