#!/bin/bash
# Runs the Qt Creator gdb dumper bridge headless (without Qt Creator) and prints
# the Locals view as text.
#
# usage: run_dumper.sh <binary> <helper.py> <file:line> [inferiorcalls 0|1] [name filters...]
# example:
#   ./run_dumper.sh ../build/DebugHelperTest ../../IBK/debugging/ibktypes.py main.cpp:181 1 para flag
set -e
BIN=$1; HELPER=$(realpath "$2"); BP=$3; INF=${4:-1}; shift 4 || shift $#
QTC_DEBUGGER_DIR=${QTC_DEBUGGER_DIR:-/usr/share/qtcreator/debugger}
TMP=$(mktemp -d)
EXP='{"local":100,"local.model":100,"local.model.m_para":100,"local.model.m_flag":100,"local.paraVec":100,"local.flagVec":100,"local.unitVec":100,"local.paraPtr":100,"local.paraHeap":100,"local.paraMap":100,"local.p":100,"local.pPtr":100,"local.u":100,"local.f":100}'
cat > $TMP/cmds.gdb <<EOT
set pagination off
python sys.path.insert(1, '$QTC_DEBUGGER_DIR/')
python from gdbbridge import *
python theDumper.addDumperModule({"path":"$HELPER"})
python theDumper.loadDumpers({"token":1})
break $BP
run
python theDumper.fetchVariables({"token":2,"fancy":1,"autoderef":1,"dyntype":1,"passexceptions":1,"expanded":$EXP,"partialvar":"","qobjectnames":0,"displaystringlimit":100,"nativemixed":0,"stringcutoff":10000,"allowinferiorcalls":$INF})
EOT
timeout 120 gdb -q -batch -x $TMP/cmds.gdb "$BIN" > $TMP/out.raw 2>&1 || true
echo "dumper exceptions: $(grep -c 'CAUGHT EXCEPTION' $TMP/out.raw)   (raw output: $TMP/out.raw)"
python3 "$(dirname "$0")/decode.py" $TMP/out.raw "$@"
