#!/usr/bin/env python3
"""Compare every generated personality parsed back from the compiled object with
its source (plist or upstream JSON, CFBundleIdentifier removed). Static check."""
import importlib.util, json, plistlib, sys
from pathlib import Path
here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("c", here / "check-config-tables.py"); c = importlib.util.module_from_spec(spec); spec.loader.exec_module(c)
obj, sel = sys.argv[1], Path(sys.argv[2])
arr = c.P(c.cstrings(obj)[0]).obj()
def norm(v):
    if isinstance(v, tuple): return v[1]
    if isinstance(v, dict): return {k: norm(x) for k, x in v.items()}
    if isinstance(v, list): return [norm(x) for x in v]
    return v
want = []
for s in json.loads(sel.read_text())["sources"]:
    p = sel.parent / s["file"]
    d = json.loads(p.read_text())["personalities"] if p.suffix == ".json" else plistlib.loads(p.read_bytes()).get("IOKitPersonalities", {})
    for n, v in d.items():
        v = dict(v); v.pop("CFBundleIdentifier", None); want.append(v)
got = [norm(x) for x in arr[2:-1]]
ok = got == want
print(json.dumps({"generated": len(got), "sources": len(want), "identical": ok}))
sys.exit(0 if ok else 1)
