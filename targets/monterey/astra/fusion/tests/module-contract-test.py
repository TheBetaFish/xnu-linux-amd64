#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""GPT-6 (OpenAI Codex), simulated table/recipe checks only. No module build."""
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile

if not __debug__:
    raise SystemExit("run without -O")
root = Path(__file__).resolve().parents[1]
script = root / "recipes/astra-xnu-module.sh"
subprocess.run(["bash", "-n", str(script)], check=True)
module = script.read_text()
owner = (root / "recipes/astra-owner-build.sh").read_text()
required = re.search(r"(?ms)^required=\(([^)]+)\)", module)[1].split()
manifest = owner[owner.index('(cd "$work"; sha256sum astra-owner.source'):].split("> astra-owner.sha256")[0]
for item in required:
    assert manifest.split().count(item) == 1, item
print("PASS matching owner and module receipt paths", len(required))
for source in ("docs/100UHhXH-loader-inputs.sha256", "docs/100UHhXH-fki-imports"):
    assert hashlib.sha256((root/source).read_bytes()).hexdigest() in module
imports = root / "docs/100UHhXH-fki-imports"
names = imports.read_text().splitlines()
assert len(names) == len(set(names)) == 6
fki_fn = re.search(r"(?ms)^check_fki_exports\(\) \{.*?^\}", module)[0]
rows = [f"0x00000000\t{n}\tvmlinux\tEXPORT_SYMBOL\t" for n in names]
tests = {
    "six FKI, unrelated export and reordered records": [*rows[::-1], "0x00000000 bh_end_read vmlinux EXPORT_SYMBOL"],
    "missing": rows[1:],
    "duplicate instead of missing": [*rows[1:], rows[1]],
    "extra": [*rows, rows[0].replace(names[0],"fki_surplus")],
    "unexpected CRC": [*rows[1:],rows[0].replace("0x00000000","0x11111111")],
    "foreign provider": [*rows[1:],rows[0].replace("vmlinux","provider")],
    "different export class": [*rows[1:],rows[0].replace("EXPORT_SYMBOL","EXPORT_SYMBOL_GPL")],
    "namespace": [*rows[1:],rows[0]+"namespace"],
}
with tempfile.TemporaryDirectory() as tmp:
    table = Path(tmp)/"Module.symvers"
    for i,(name,case) in enumerate(tests.items()):
        table.write_text("\n".join(case)+"\n")
        proc = subprocess.run(["bash","-euc",fki_fn + '\ncheck_fki_exports "$1" "$2"',
                               "test",str(imports),str(table)], capture_output=True, text=True)
        assert proc.returncode == int(i != 0), (name,proc.stderr)
        if not i:
            assert sorted(proc.stdout.splitlines()) == sorted(rows)
        print("PASS", name)
