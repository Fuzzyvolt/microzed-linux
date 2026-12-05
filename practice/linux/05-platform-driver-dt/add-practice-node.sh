#!/bin/sh
# Laptop: write a COPY of the board's device tree blob (.dtb) with a
# /practice node added. The input file is never changed.
#
# Usage:
#   sh add-practice-node.sh <board.dtb> <output.dtb>
#
# Settings (environment variables), for the exercises in README.md:
#   COMPAT    compatible string     default: fabio,practice
#   STATUS    okay or disabled      default: okay
#   GREETING  practice,greeting     default: Hello from the device tree
#   REPEAT    practice,repeat       default: 3
#
# Examples:
#   sh add-practice-node.sh board.dtb practice.dtb
#   COMPAT=fabio,wrong sh add-practice-node.sh board.dtb practice.dtb
#   STATUS=disabled    sh add-practice-node.sh board.dtb practice.dtb
#
# The node it adds is the same as writing this in a .dts source:
#
#   / {
#       practice {
#           compatible = "fabio,practice";
#           practice,greeting = "Hello from the device tree";
#           practice,repeat = <3>;
#           status = "okay";
#       };
#   };
#
# Needs fdtget/fdtput/dtc:  sudo apt install device-tree-compiler
# (already installed if microzed/board/post-image-dt.sh runs on this laptop).
set -e

IN=${1:?usage: $0 <board.dtb> <output.dtb>}
OUT=${2:?usage: $0 <board.dtb> <output.dtb>}

COMPAT=${COMPAT:-fabio,practice}
STATUS=${STATUS:-okay}
GREETING=${GREETING:-Hello from the device tree}
REPEAT=${REPEAT:-3}
NODE=/practice

for tool in fdtget fdtput dtc; do
	if ! command -v $tool >/dev/null; then
		echo "$tool missing (sudo apt install device-tree-compiler)"
		exit 1
	fi
done

if [ "$IN" = "$OUT" ]; then
	echo "Refusing to overwrite the input. Write to another file."
	exit 1
fi

# Start from a fresh copy every time, so running the script twice with
# different settings does not stack changes.
cp "$IN" "$OUT"

# Create the node if the input does not have it yet, then (re)write all
# its properties.
if ! fdtget "$OUT" $NODE compatible >/dev/null 2>&1; then
	fdtput -c "$OUT" $NODE
fi
fdtput -t s "$OUT" $NODE compatible "$COMPAT"
fdtput -t s "$OUT" $NODE practice,greeting "$GREETING"
fdtput -t u "$OUT" $NODE practice,repeat "$REPEAT"
fdtput -t s "$OUT" $NODE status "$STATUS"

echo "Wrote $OUT. The node, decompiled back from the blob:"
dtc -q -I dtb -O dts "$OUT" | sed -n '/^\tpractice {/,/^\t};/p'
