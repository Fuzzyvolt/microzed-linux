"""Step a compiled example in gdb and save every line with the values it had BEFORE that line ran.

    gcc -g -O0 example.c -o ex
    TRACE_VARS="room.next room.count avg" TRACE_OUT=trace.json gdb -q -batch -x trace.py ./ex

TRACE_VARS are C expressions, separated by spaces, read in main() (so without spaces inside them).
Writes [{"line": 41, "fn": "main", "values": ["0", ...]}, ...]. Line numbers are those of the file.
Functions from other files (printf, a fake HAL) are skipped.
"""
import json
import os

import gdb

VARS = os.environ.get('TRACE_VARS', '').split()
LIMIT = int(os.environ.get('TRACE_LIMIT', '2000'))
for c in ('set pagination off', 'set confirm off', 'break main', 'run'):
    gdb.execute(c)
main_file = gdb.selected_frame().find_sal().symtab.fullname()
out = []


def value(name):
    try:
        return str(gdb.parse_and_eval(name))
    except gdb.error:
        return None


while len(out) < LIMIT:
    try:
        frame = gdb.selected_frame()
    except gdb.error:
        break                                   # the program has ended
    sal = frame.find_sal()
    if sal.symtab is None or sal.symtab.fullname() != main_file:
        if frame.older() is None:
            break                               # main has returned
        try:
            gdb.execute('finish', to_string=True)
        except gdb.error:
            break
        continue
    top = frame
    while top.name() != 'main' and top.older() is not None:
        top = top.older()
    top.select()
    values = [value(v) for v in VARS]
    frame.select()
    out.append({'line': sal.line, 'fn': frame.name(), 'values': values})
    gdb.execute('step', to_string=True)

with open(os.environ.get('TRACE_OUT', 'trace.json'), 'w') as f:
    json.dump(out, f)
print('trace:', len(out), 'steps')
