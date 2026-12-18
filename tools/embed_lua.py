"""Turn Lua scripts into C byte arrays so the game needs no external scripts."""
import pathlib
import sys

output, *scripts = sys.argv[1:]
lines = ["/* Generated automatically. Do not edit. */"]
for script in scripts:
    path = pathlib.Path(script)
    data = path.read_bytes()
    lines.append(f"static const unsigned char lua_{path.stem}[] = {{")
    for i in range(0, len(data), 20):
        lines.append("    " + ", ".join(str(b) for b in data[i:i+20]) + ",")
    lines.append("    0\n};")
pathlib.Path(output).write_text("\n".join(lines) + "\n", encoding="utf-8")
