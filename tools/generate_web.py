#!/usr/bin/env python3
# KinderRadio packaging additions, 2026-11-27; GPL-3.0-only.
from pathlib import Path
import argparse,gzip
ROOT=Path(__file__).resolve().parents[1]
def generate(check=False):
    changed=[]
    for p in sorted((ROOT/'web').iterdir()):
        if not p.is_file():continue
        dest=ROOT/'yoRadio/data/www'/p.name
        if p.name!='theme.css':dest=dest.with_name(dest.name+'.gz');data=gzip.compress(p.read_bytes(),mtime=0)
        else:data=p.read_bytes()
        if not dest.exists() or dest.read_bytes()!=data:
            changed.append(str(dest.relative_to(ROOT)))
            if not check:dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
    data=gzip.compress((ROOT/'web/classic.html').read_bytes(),mtime=0)
    header='// Generated from web/classic.html by tools/generate_web.py.\n#pragma once\nstatic const unsigned char classicPageGzip[] PROGMEM = {\n'+','.join(map(str,data))+'\n};\n'
    dest=ROOT/'yoRadio/src/core/classic_page.h'
    if not dest.exists() or dest.read_text()!=header:
        changed.append(str(dest.relative_to(ROOT)))
        if not check:dest.write_text(header)
    if check and changed:raise SystemExit('Generate web assets first: '+', '.join(changed))
    print('Web assets verified.' if check else 'Web assets generated.')
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('--check',action='store_true');generate(a.parse_args().check)
