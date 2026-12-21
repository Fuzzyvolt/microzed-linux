"""Record the order in which the lines of an example run, in every task or thread, with values.

    gcc -g -O0 example.c -o ex
    TRACE_FILE=example.c TRACE_VARS="count lamp.on" TRACE_LIMIT=300 TRACE_OUT=trace.json \\
        gdb -q -batch -x trace_lines.py ./ex

For programs that trace.py can't follow by stepping: several FreeRTOS tasks, or interrupts from a
signal. It puts a breakpoint on every line of TRACE_FILE instead. Each entry is
{"line": 41, "fn": "blink", "values": [...]}: the values BEFORE that line ran, null when the
expression can't be read there. A breakpoint is on the first instruction of a line, so a for loop
shows only its start.
"""
import json
import os

import gdb

FILE = os.environ['TRACE_FILE']
VARS = os.environ.get('TRACE_VARS', '').split()
LIMIT = int(os.environ.get('TRACE_LIMIT', '300'))
for c in ('set pagination off', 'set confirm off', 'set breakpoint pending off', 'set print thread-events off',
          'handle SIGALRM nostop noprint pass', 'handle SIGUSR1 nostop noprint pass', 'break main', 'run'):
    gdb.execute(c, to_string=True)
table = gdb.selected_frame().find_sal().symtab
lines = sorted(table.linetable().source_lines()) if table.filename.endswith(FILE) else []
for n in lines:
    gdb.execute('break %s:%d' % (FILE, n), to_string=True)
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
        break
    sal = frame.find_sal()
    if sal.symtab and sal.symtab.filename.endswith(FILE):
        out.append({'line': sal.line, 'fn': frame.name(), 'values': [value(v) for v in VARS]})
    try:
        gdb.execute('continue', to_string=True)
    except gdb.error:
        break
with open(os.environ.get('TRACE_OUT', 'trace.json'), 'w') as f:
    json.dump(out, f)
print('trace:', len(out), 'lines run')
gdb.execute('kill', to_string=True) if gdb.selected_inferior().pid else None
