#!/bin/sh
# Laptop: write a COPY of the board's device tree blob (.dtb) with a
# /practice-button node added. The input file is never changed.
#
# Usage:
#   sh add-button-node.sh <board.dtb> <output.dtb>
#
# Settings (environment variables):
#   COMPAT    compatible string          default: fabio,practice-button
#   STATUS    okay or disabled           default: okay
#   DEBOUNCE  debounce-interval, ms      default: 20
#   LINE      GPIO line of the button    default: 51 (MIO51 = PB1)
#
# The node it adds is the same as writing this in a .dts source:
#
#   / {
#       practice-button {
#           compatible = "fabio,practice-button";
#           button-gpios = <&gpio0 51 0>;   /* MIO51 = PB1, 0 = active high */
#           debounce-interval = <20>;       /* ms */
#           status = "okay";
#       };
#   };
#
# &gpio0 is the Zynq GPIO controller, /axi/gpio@e000a000. In a .dtb a
# reference is stored as that node's "phandle" number; the script looks it
# up (and gives the node one if it has none, like post-image-dt.sh).
#
# The board's /myled node already uses line 51 too. Both nodes can be in
# the tree; only one driver can hold the line at a time (README).
#
# To keep exercise 05's /practice node as well, give its practice.dtb as
# the input instead of the original.
#
# Needs fdtget/fdtput/dtc:  sudo apt install device-tree-compiler
set -e

IN=${1:?usage: $0 <board.dtb> <output.dtb>}
OUT=${2:?usage: $0 <board.dtb> <output.dtb>}

COMPAT=${COMPAT:-fabio,practice-button}
STATUS=${STATUS:-okay}
DEBOUNCE=${DEBOUNCE:-20}
LINE=${LINE:-51}
NODE=/practice-button
GPIO_NODE=/axi/gpio@e000a000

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

if ! fdtget "$OUT" $GPIO_NODE compatible >/dev/null 2>&1; then
	echo "$GPIO_NODE not found in $IN: is this the MicroZed's .dtb?"
	exit 1
fi

# The GPIO controller's phandle; give it one if it has none.
GPIO_PH=$(fdtget -t u "$OUT" $GPIO_NODE phandle 2>/dev/null || true)
if [ -z "$GPIO_PH" ]; then
	max=$(dtc -q -I dtb -O dts "$OUT" \
		| sed -n 's/.*phandle = <\(0x[0-9a-fA-F]*\)>.*/\1/p' \
		| while read -r h; do printf '%d\n' "$h"; done | sort -n | tail -n1)
	GPIO_PH=$(( ${max:-0} + 1 ))
	fdtput -t u "$OUT" $GPIO_NODE phandle $GPIO_PH
fi

# Create the node if the input does not have it yet, then (re)write all
# its properties.
if ! fdtget "$OUT" $NODE compatible >/dev/null 2>&1; then
	fdtput -c "$OUT" $NODE
fi
fdtput -t s "$OUT" $NODE compatible "$COMPAT"
fdtput -t u "$OUT" $NODE button-gpios "$GPIO_PH" "$LINE" 0
fdtput -t u "$OUT" $NODE debounce-interval "$DEBOUNCE"
fdtput -t s "$OUT" $NODE status "$STATUS"

echo "Wrote $OUT (gpio0 phandle $GPIO_PH). The node, decompiled back from the blob:"
dtc -q -I dtb -O dts "$OUT" | sed -n '/^\tpractice-button {/,/^\t};/p'
