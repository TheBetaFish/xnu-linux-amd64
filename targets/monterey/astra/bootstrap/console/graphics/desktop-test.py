#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
base=Path(__file__).resolve().parent
name=sys.argv.pop(1)
assert name.isalnum()
s=(base/'test.py').read_text().replace('dev1',name).replace("tx('fbserial')","tx('desktop')").replace("from wire import Adapter","from actions import Desktop").replace('view=Adapter(True)','view=Desktop(False)')
exec(compile(s,'desktop-test.py','exec'))
