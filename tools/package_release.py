#!/usr/bin/env python3
# KinderRadio packaging additions, 2026-11-27; GPL-3.0-only.
from pathlib import Path
import argparse,json,hashlib,shutil,subprocess,zipfile,gzip,re
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description='Prepare a local release; never uploads anything.')
p.add_argument('--build-dir',type=Path,default=ROOT/'.build/s3');p.add_argument('--esp32-package',type=Path,required=True,help='Arduino data directory/packages/esp32');p.add_argument('--esptool',type=Path);p.add_argument('--mkspiffs',type=Path);a=p.parse_args()
info=json.loads((ROOT/'release-info.json').read_text());version=info['version'];build=a.build_dir.resolve();package=a.esp32_package.resolve()
esp=a.esptool or package/'tools/esptool_py/4.9.dev3/esptool';mk=a.mkspiffs or package/'tools/mkspiffs/0.2.3/mkspiffs'
bootapp=package/('hardware/esp32/'+info['core']+'/tools/partitions/boot_app0.bin')
app=build/'yoRadio.ino.bin';assert app.is_file() and app.stat().st_size<=0x1e0000
raw=(build/'yoRadio.ino.partitions.bin').read_bytes();parts={}
for i in range(0,len(raw),32):
 b=raw[i:i+32]
 if b[:2]!=b'\xaaP':break
 parts[b[12:28].split(b'\0')[0].decode()]=(int.from_bytes(b[4:8],'little'),int.from_bytes(b[8:12],'little'))
assert parts['app0']==(0x10000,0x1e0000) and parts['spiffs']==(0x3d0000,0x20000)
out=ROOT/'dist'/version;web=out/'web-flasher';shutil.copytree(ROOT/'web-flasher',web,dirs_exist_ok=True);fw=web/'firmware'/version;fw.mkdir(parents=True,exist_ok=True)
subprocess.run([str(esp),'--chip','esp32s3','merge_bin','-o',str(fw/'KinderRadio.merged.bin'),'--flash_mode','dio','--flash_freq','80m','--flash_size','4MB','0x0',str(build/'yoRadio.ino.bootloader.bin'),'0x8000',str(build/'yoRadio.ino.partitions.bin'),'0xe000',str(bootapp),'0x10000',str(app)],check=True)
subprocess.run([str(mk),'-c',str(ROOT/'yoRadio/data'),'-b','4096','-p','256','-s','131072',str(fw/'KinderRadio.spiffs.bin')],check=True,stdout=subprocess.DEVNULL)
shutil.copy2(app,fw/'KinderRadio.application.bin');assert (fw/'KinderRadio.merged.bin').read_bytes()[0x10000:]==app.read_bytes()
assert (fw/'KinderRadio.spiffs.bin').stat().st_size==0x20000
manifest={'name':'KinderRadio','version':version,'new_install_prompt_erase':True,'builds':[{'chipFamily':'ESP32-S3','parts':[{'path':'KinderRadio.merged.bin','offset':0},{'path':'KinderRadio.spiffs.bin','offset':0x3d0000}]}]}
(fw/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
release={'status':'ready' if info['licenseReview']=='closed' else 'draft','version':version,'manifest':version+'/manifest.json','hardwareVerified':False,'licenseReview':info['licenseReview'],'sha256':{p['path']:hashlib.sha256((fw/p['path']).read_bytes()).hexdigest() for p in manifest['builds'][0]['parts']}}
(web/'firmware/release.json').write_text(json.dumps(release,indent=2)+'\n')
# Complete editable source, license evidence and build scripts alongside binaries.
with zipfile.ZipFile(web/'source.zip','w',zipfile.ZIP_DEFLATED) as z:
 for f in sorted(ROOT.rglob('*')):
  rel=f.relative_to(ROOT)
  if not f.is_file() or any(x in {'.git','.build','dist','__pycache__'} for x in rel.parts) or f.name=='.DS_Store':continue
  z.write(f,rel)
with zipfile.ZipFile(web/'source.zip') as z:assert z.testzip() is None
shutil.copy2(ROOT/'LICENSE',web/'LICENSE.txt');shutil.copy2(ROOT/'THIRD_PARTY_NOTICES.md',web/'THIRD_PARTY_NOTICES.md')
(out/'SHA256SUMS.txt').write_text('\n'.join(hashlib.sha256(f.read_bytes()).hexdigest()+'  '+str(f.relative_to(out)) for f in sorted(out.rglob('*')) if f.is_file() and f.name!='SHA256SUMS.txt')+'\n')
print('Prepared',out,'status:',release['status'])
