#!/usr/bin/env python3
# KinderRadio packaging additions, 2026-11-27; GPL-3.0-only.
from pathlib import Path
import argparse,json,subprocess,os
from generate_web import generate,ROOT
p=argparse.ArgumentParser();p.add_argument('--cli',default=os.environ.get('ARDUINO_CLI','arduino-cli'));p.add_argument('--config');p.add_argument('--build-dir',type=Path,default=ROOT/'.build/s3');a=p.parse_args()
info=json.loads((ROOT/'release-info.json').read_text());generate();a.build_dir=a.build_dir.resolve();a.build_dir.mkdir(parents=True,exist_ok=True)
cmd=[a.cli]
if a.config:cmd+=['--config-file',str(Path(a.config).resolve())]
cmd+=['compile','--fqbn',info['fqbn'],'--libraries',str(ROOT/'libraries'),'--build-path',str(a.build_dir),str(ROOT/'yoRadio')]
print('Compiling',info['version'],flush=True)
with (a.build_dir/'build.log').open('w') as f:r=subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT)
if r.returncode:raise SystemExit('Compilation failed: '+str(a.build_dir/'build.log'))
app=a.build_dir/'yoRadio.ino.bin'
if not app.is_file() or app.stat().st_size>0x1e0000:raise SystemExit('Missing/oversized application')
print('Build OK:',app,app.stat().st_size,'bytes')
