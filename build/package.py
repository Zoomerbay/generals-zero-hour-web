#!/usr/bin/env python3
"""Puts the compiled engine where the page expects it: package.py <build folder> <page folder>"""
import gzip, shutil, sys
from pathlib import Path

built, page = Path(sys.argv[1]), Path(sys.argv[2])
code = (built / 'GeneralsXZH.js').read_text('utf-8')
# The page notes who asks for more memory, to explain a stop when there is none left.
before = 'requestedSize>>>=0;abortOnCannotGrowMemory(requestedSize)'
if code.count(before) != 1:
    sys.exit('GeneralsXZH.js is not as expected: use the Emscripten version given in build/README.md.')
code = code.replace(before, 'requestedSize>>>=0;globalThis.zhPlein?.(requestedSize,new Error().stack);abortOnCannotGrowMemory(requestedSize)')
(page / 'moteur.js').write_text(code, 'utf-8')
(page / 'moteur-code.bin').write_bytes(gzip.compress((built / 'GeneralsXZH.wasm').read_bytes(), 9, mtime=0))
shutil.copyfile(built / 'GeneralsXZH.data', page / 'moteur-police.bin')
print('The engine is in', page)
