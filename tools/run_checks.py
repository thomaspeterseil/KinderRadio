#!/usr/bin/env python3
from pathlib import Path
import subprocess,argparse
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--node',default='node');a=p.parse_args();failed=[];count=0
for test in sorted((ROOT/'tests').glob('*test.py')):
 print('CHECK',test.name,flush=True);count+=1
 if subprocess.run(['python3',str(test)]).returncode:failed.append(test.name)
for name in ['upload_request_test.cjs','station_csv_test.cjs']:
 count+=1
 if subprocess.run([a.node,str(ROOT/'tests'/name)]).returncode:failed.append(name)
print('Checks:',count,'Failed:',failed)
raise SystemExit(bool(failed))
