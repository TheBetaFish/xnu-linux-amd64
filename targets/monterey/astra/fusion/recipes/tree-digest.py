#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-only
"""One SHA-256 for a whole source tree. Claude (Anthropic), Astra 1.

Line per entry, sorted by path bytes:
  F <mode octal> <sha256> <path>   regular file (mode: 644 or 755)
  L <target> <path>                symbolic link
Directories are implied. Any other type refuses. Prints the SHA-256 of the
concatenated lines; with --list also prints the lines to stderr.
"""
import hashlib, os, stat, sys


def entries(root):
    root = os.fsencode(root)
    out = []
    def fail_walk(exc):
        raise exc
    if not os.path.isdir(root):
        raise SystemExit("expected a source directory")
    for d, dirs, files in os.walk(root, onerror=fail_walk):
        dirs.sort()
        for name in dirs + files:
            p = os.path.join(d, name)
            rel = os.path.relpath(p, root)
            st = os.lstat(p)
            if stat.S_ISLNK(st.st_mode):
                out.append((rel, b"L " + os.readlink(p) + b" " + rel))
                if name in dirs:
                    dirs.remove(name)
            elif stat.S_ISREG(st.st_mode):
                h = hashlib.sha256()
                with open(p, "rb") as f:
                    for blk in iter(lambda: f.read(1 << 20), b""):
                        h.update(blk)
                mode = b"755" if st.st_mode & 0o111 else b"644"
                out.append((rel, b"F " + mode + b" " + h.hexdigest().encode() + b" " + rel))
            elif not stat.S_ISDIR(st.st_mode):
                raise SystemExit(f"unexpected file type: {rel!r}")
    return [line for _, line in sorted(out)]


if __name__ == "__main__":
    lines = entries(sys.argv[-1])
    if "--list" in sys.argv:
        sys.stderr.buffer.write(b"\n".join(lines) + b"\n")
    print(hashlib.sha256(b"\n".join(lines) + b"\n").hexdigest())
