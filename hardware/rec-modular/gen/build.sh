#!/bin/sh
# Rebuild everything from design.py: schematic, checks, board, factory files.  macOS with KiCad 10 and poppler.
set -e
cd "$(dirname "$0")"
KICAD=/Applications/KiCad/KiCad.app/Contents
PY=$KICAD/Frameworks/Python.framework/Versions/Current/bin/python3
K=$KICAD/MacOS/kicad-cli
quiet() { grep -v "assert\b\|wxApp" || true; }
OUT=..
mkdir -p ../work

# KiCad only reads the project's rules when a project file is present
[ -f $OUT/rec-modular.kicad_pro ] || echo '{"meta":{"filename":"rec-modular.kicad_pro","version":3}}' > $OUT/rec-modular.kicad_pro

echo "== schematic"
python3 schematic.py $OUT
$K sch erc --severity-all --exit-code-violations -o ../work/erc.rpt $OUT/rec-modular.kicad_sch 2>/dev/null
$K sch export netlist --format kicadsexpr -o ../work/netlist.net $OUT/rec-modular.kicad_sch >/dev/null 2>&1
python3 netcmp.py ../work/netlist.net

echo "== board"
$PY board.py ../work/stage1.kicad_pcb 2>&1 | quiet
$PY route.py ../work/stage1.kicad_pcb ../work/stage2.kicad_pcb 2>&1 | quiet
$PY finish.py ../work/stage2.kicad_pcb $OUT/rec-modular.kicad_pcb 2>&1 | quiet
# the planes are filled here, so that the spacing rules in rec-modular.kicad_dru apply to them
$K pcb drc --refill-zones --save-board --schematic-parity --severity-error --severity-warning --format json -o ../work/drc.json $OUT/rec-modular.kicad_pcb >/dev/null 2>&1
python3 drcshow.py ../work/drc.json
echo "== spacing check and factory files (together: neither needs the other)"
$PY gapcheck.py > ../work/gap.txt 2>&1 & gap=$!
python3 export.py
wait $gap || { cat ../work/gap.txt; exit 1; }
quiet < ../work/gap.txt
