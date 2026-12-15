#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0-only
"""Range and first-stop receipt for one R112 candidate KVM boot.

Claude (Anthropic). Candidate successor of recipes/og6-range.py and
pmap-6891/receipt.py (both kept unchanged as historical originals). The
kernel log now has its own serial port (kernel.log); the terminal stream is
serial.log. Expected loader values come from EXPECT (written by the stage
from the bound artifact), never from the log under test. A value the
stage could not derive is reported as unverified, never as passed.

Usage: receipt.py KERNEL_LOG SERIAL_LOG EXPECT_JSON
"""
import json, re, sys
from pathlib import Path

MIB = 1 << 20
SYSLOG = re.compile(r'^<(\d+)>(?:\[[ 0-9.]+\] )?(.*)$')
# Kernel log console (ttyS1). Origins: Linux itself, the FKI provider and
# loader ("fki: "), and PID 1 with the controller ("xnufusion: ", written to
# /dev/kmsg). Any line at KERN_CRIT or more severe also counts.
KERNEL_STOPS = ("Kernel panic - not syncing", "fki: xnu: no RAM for the kernel", "fki: xnu: first RAM range is unusable",
                "fki: view rejected ", "fki: page rejected ", "fki: import rejected ", "fki: uret rejected ",
                "fki: first failure ", "fki: failed worker ", "fki: XNU panic", "fki: XNU debugger state",
                "fki: console: ")
PID1_STOPS = ("xnufusion: Linux startup failed", "xnufusion: Fusion session failed", "xnufusion: FKI start failed",
              "xnufusion: Session interrupted", "xnufusion: Session ended unexpectedly", "xnufusion: md0 reader")
# User terminal (ttyS0): only XNU's own console output before the first
# prompt is system output; after it the stream is the interactive session
# and its text is never a diagnosis.
CONSOLE_STOPS = ("panic(", "Kernel trap at ")


def inspect(raw, expect):
    blocks = [(int(a, 16), int(b, 16) + 1) for a, b in
              re.findall(r'BIOS-e820: \[mem (0x[0-9a-f]+)-(0x[0-9a-f]+)\]\s+System RAM', raw)]
    dma = re.search(r'\bDMA32\s+\[mem (0x[0-9a-f]+)-(0x[0-9a-f]+)\]', raw)
    zone = (int(dma[1], 16), int(dma[2], 16) + 1) if dma else None

    def covered(start, end):
        return bool(zone and zone[0] <= start and end <= zone[1] and any(lo <= start and end <= hi for lo, hi in blocks))

    def value(name):
        m = re.search('fki: xnu: ' + re.escape(name) + r' (0x[0-9a-fA-F]+)', raw)
        return int(m[1], 16) if m else None

    fields = {n: value(n) for n in ('RAM ranges', 'RAM bytes', 'kernel slide', 'boot_args', 'ksize', 'vstart')}
    report = dict(e820_ram=[[hex(x), hex(y)] for x, y in blocks], dma32=[hex(i) for i in zone] if zone else None,
                  loader={k: hex(v) if v is not None else None for k, v in fields.items()})
    if None in fields.values():
        report['placement'] = 'NO_COMPLETE_LOADER_RECEIPT'
        return report
    pa, size = fields['kernel slide'], fields['RAM bytes']
    end, reach = pa + size, pa + 0x100000 + fields['ksize'] + 16 * MIB

    def against(key, actual):
        want = expect.get(key)
        return None if want is None else actual == want

    checks = dict(one_loan=fields['RAM ranges'] == 1, size=size == 256 * MIB,
                  base=pa in (256 * MIB, 512 * MIB, 768 * MIB), low=end <= 1 << 32,
                  memory_map=covered(pa, end), early=reach <= min(1000 * MIB, end),
                  args=against('args_offset', fields['boot_args'] - pa),
                  ksize=against('ksize', fields['ksize']),
                  vstart=against('vstart_unslid', fields['vstart'] - pa))
    report.update(grant_end_exclusive=hex(end), early_end_exclusive=hex(reach), checks=checks)
    if any(v is False for v in checks.values()):
        report['placement'] = 'RANGE_REVIEW_REQUIRED'
    elif any(v is None for v in checks.values()):
        report['placement'] = 'RANGE_PARTLY_UNVERIFIED'
    else:
        report['placement'] = 'LOADER_RANGE_VERIFIED'
    return report


def kernel_lines(raw):
    """(line number, level or None, text) of the kernel log console."""
    for n, line in enumerate(raw.split('\n'), 1):
        m = SYSLOG.match(line.rstrip('\r'))
        yield (n, int(m[1]) & 7, m[2]) if m else (n, None, line.rstrip('\r'))


def first_stop(kernel, terminal):
    """Earliest stop per origin, each in its own stream order."""
    found = {}
    for n, level, text in kernel_lines(kernel):
        body = text.split('] ', 1)[1] if text.startswith('[') and '] ' in text else text
        origin = 'pid1' if 'xnufusion: ' in body else 'kernel'
        if origin in found:
            continue
        stops = PID1_STOPS if origin == 'pid1' else KERNEL_STOPS
        if any(key in body for key in stops) or (level is not None and level <= 2):
            found[origin] = dict(line=n, level=level, text=body[:300])
    system = terminal.split('dsh$ ', 1)[0]
    for n, line in enumerate(system.split('\n'), 1):
        if any(key in line for key in CONSOLE_STOPS):
            found['xnu-console'] = dict(line=n, text=line.rstrip('\r')[:300])
            break
    return found


def main(kernel_log, serial_log, expect_json):
    kernel = Path(kernel_log).read_bytes().decode(errors='replace') if Path(kernel_log).is_file() else ''
    terminal = Path(serial_log).read_bytes().decode(errors='replace') if Path(serial_log).is_file() else ''
    expect = json.loads(Path(expect_json).read_text())
    result = inspect(kernel, expect)
    result['first_stop'] = first_stop(kernel, terminal) or None
    # XNU's own console output before the first prompt only, never user text.
    result['bsd_wait'] = '!BSD' in terminal.split('dsh$ ', 1)[0]
    result['note'] = 'first_stop null, QEMU exit or absent !BSD alone do not prove a successful boot'
    return result


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    print(json.dumps(main(*sys.argv[1:]), indent=2))
