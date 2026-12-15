# SPDX-License-Identifier: GPL-2.0-only
"""The one profile selection of the R112 candidate and everything derived
from it. Claude (Anthropic).

A profile is chosen once, explicitly, by `r112-owner-stage.py prepare
PROFILE`, and recorded in stage/selection.json. Every later step reads it
from there. Nothing derives a product identity from CONFIG_DEBUG_ENTRY,
XNU DEBUG/RELEASE, a file name suffix or `quiet`.
"""
import hashlib

PROFILES = ('development', 'production')
PRODUCTION_BLOCKER = ('production profile refused before packaging: it needs a production root, init, '
                      'console service and shell compatible with this XNU, and none exists. '
                      'The R112 root is a private development regression only.')

# What each profile selects. The production column is the reviewed target;
# it is never packaged while PRODUCTION_BLOCKER stands.
DERIVED = {
    'development': dict(
        kconfig='parent .config (e9d690b7), unchanged',
        controller_profile='development',
        grub='boot/grub.cfg (private serial guest: manual entry, kernel log on ttyS1)',
        root='R112 development root (owner.cpio 3ede746b), private regression only',
        diagnostics='kept (CONFIG_DEBUG_ENTRY receipts, DP361 messages, grant notes)'),
    'production': dict(
        kconfig='parent .config + config/production-debug-off.fragment, reviewed with olddefconfig on the build host',
        controller_profile='production',
        grub='not written: needs the physical console decision (VT, framebuffer, USB HID)',
        root='absent (blocker)',
        diagnostics='development probes, statistics and receipts compiled out'),
}


def select(value):
    """Refuse an omitted, unknown or mixed profile; refuse production."""
    if not isinstance(value, str) or value not in PROFILES:
        raise SystemExit(f'profile must be one of {PROFILES}, got {value!r}')
    if value == 'production':
        raise SystemExit(PRODUCTION_BLOCKER)
    return value


def _once(text, old, new, what):
    if text.count(old) != 1:
        raise SystemExit(f'{what}: expected one {old!r}')
    return text.replace(old, new)


def stamp_controller(source, profile, console_sha):
    """terminal.py with its profile. It must already pin console.py."""
    text = source.decode()
    if text.count(f'"console.py": "{console_sha}",') != 1:
        raise SystemExit('terminal.py does not pin the candidate console.py')
    return _once(text, 'PROFILE = None\n', f'PROFILE = "{select(profile)}"\n', 'terminal.py').encode()


def stamp_init(source, terminal):
    """init with the digest of the stamped terminal.py it will execute."""
    digest = hashlib.sha256(terminal).hexdigest()
    return _once(source.decode(), 'TERMINAL_SHA256=None\n', f'TERMINAL_SHA256="{digest}"\n', 'init').encode()


def check_args(terminal, recorded_bootargs):
    """terminal.json and the controller must carry the same XNU arguments."""
    line = f'ARGS = "{recorded_bootargs}"\n'
    if terminal.decode().count(line) != 1:
        raise SystemExit('terminal.json bootargs differ from the controller ARGS')
