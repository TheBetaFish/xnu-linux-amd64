#!/usr/bin/env python3
"""Parse gIOKernelConfigTables from a compiled KernelConfigTables object with the
OSUnserialize (libkern/c++/OSUnserialize.y, xnu-8020.140.41) grammar and check
every personality against the expected class set. Static check only."""
import json, re, subprocess, sys

def cstrings(obj):
    out = subprocess.run(["llvm-objdump", "-s", "--section=__cstring", obj],
                         capture_output=True, text=True, check=True).stdout
    data = bytearray()
    for line in out.splitlines():
        m = re.match(r"^ [0-9a-f]+ ((?:[0-9a-f]{2,8} ?){1,4})", line)
        if m:
            data += bytes.fromhex(m.group(1).replace(" ", ""))
    return [s.decode() for s in bytes(data).split(b"\0") if s.startswith(b"(")]

class P:
    def __init__(s, t): s.t, s.i = t, 0
    def ws(s):
        while s.i < len(s.t):
            c = s.t[s.i]
            if c.isspace(): s.i += 1
            elif c == '#':
                while s.i < len(s.t) and s.t[s.i] != '\n': s.i += 1
            else: break
    def peek(s): s.ws(); return s.t[s.i] if s.i < len(s.t) else ''
    def eat(s, c):
        if s.peek() != c: raise SyntaxError(f"expected {c!r} at {s.i}: {s.t[s.i:s.i+40]!r}")
        s.i += 1
    def obj(s):
        c = s.peek()
        if c == '{':
            s.eat('{'); d = {}
            while s.peek() != '}':
                k = s.obj(); s.eat('='); v = s.obj(); s.eat(';')
                if not isinstance(k, str): raise SyntaxError("non-string key")
                d[k] = v
            s.eat('}'); return d
        if c in '([':
            end = ')' if c == '(' else ']'; s.eat(c); a = []
            while s.peek() != end:
                a.append(s.obj())
                if s.peek() == ',': s.eat(',')
                elif s.peek() != end: raise SyntaxError(f"bad element sep at {s.i}")
            s.eat(end); return a
        if c in "'\"":
            s.i += 1; j = s.t.index(c, s.i); v = s.t[s.i:j]; s.i = j + 1; return v
        if c == '.':
            for w, v in ((".true.", True), (".false.", False)):
                if s.t.startswith(w, s.i): s.i += len(w); return v
            raise SyntaxError("bad boolean")
        m = re.compile(r"(0x[0-9a-fA-F]+|[0-9]+)(:([0-9]+))?").match(s.t, s.i)
        if m and c.isdigit():
            s.i = m.end(); return ("num", int(m.group(1), 0), int(m.group(3) or 64))
        m = re.compile(r"[A-Za-z][A-Za-z0-9_.]*").match(s.t, s.i)
        if m: s.i = m.end(); return m.group(0)
        raise SyntaxError(f"unexpected {c!r} at {s.i}")

def main(obj, expected):
    tables = cstrings(obj)
    if len(tables) != 1: sys.exit(f"FAIL: {len(tables)} candidate table strings")
    p = P(tables[0]); arr = p.obj()
    if p.peek() != '': sys.exit("FAIL: trailing data")
    classes = [d["IOClass"] for d in arr]
    want = json.load(open(expected))
    ok = classes == want
    print(json.dumps({"personalities": len(arr), "classes": classes, "matches_expected": ok}))
    sys.exit(0 if ok else 1)

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
