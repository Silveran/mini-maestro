#!/usr/bin/env python3
"""Build Mini Maestro 0.5 for the SMK-37 Elite with native PI32v2 LLVM."""
from pathlib import Path
import argparse
import hashlib
import re
import subprocess
import sys

root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/"tools"))
import fm1pkg_make as pack

parser=argparse.ArgumentParser()
parser.add_argument("--toolchain",type=Path,required=True,help="unpacked pi32v2 LLVM 23.1.6-2")
parser.add_argument("--out",type=Path,default=root/"build")
args=parser.parse_args()
out=args.out.resolve()
out.mkdir(parents=True,exist_ok=True)
tools=args.toolchain.resolve()/"bin"
product="SMK-37 Elite_58105"
board=root/"board"
def run(name,*argv):
    return subprocess.check_output([str(tools/name),*map(str,argv)],text=True,cwd=root)
if 'Target: pi32v2' not in run('clang','--version'):
    sys.exit('A PI32v2-targeting clang is required.')
flags=['-target','pi32v2','-Os','-ffreestanding','-fno-builtin','-ffunction-sections','-fdata-sections',
       '-DBOARD_SMK37=1','-DSMK_MODEL="SMK-37 Elite"','-DAPP_NAME="MINI MAESTRO"',
       '-DAPP_VER="0.5"',f'-DFELUCCA_ID="{product}"','-DFELUCCA_UAC=0',
       '-Iboard/hal','-Iboard/src','-Iboard/gen','-Ilesson']
objects=[]
for src in ('board/crt0.S','board/hal/fm1_vec.S','board/hal/fm1_isr.S','board/src/maestro.c','lesson/main.c'):
    obj=out/(Path(src).stem+'.o')
    run('clang',*flags,'-c',src,'-o',obj)
    objects.append(obj)
elf=out/'mini-maestro.elf'
builtins=run('clang','-print-libgcc-file-name').strip()
run('ld.lld','--gc-sections','--build-id=none','-e','_start','-T',board/'app.ld','-Map='+str(out/'mini-maestro.map'),*objects,builtins,'-o',elf)
symbols={}
for line in run('llvm-nm','--defined-only',elf).splitlines():
    fields=line.split()
    if len(fields)==3: symbols[fields[2]]=int(fields[0],16)
start=0x02000120
assert symbols['_start']==start and symbols['_bss_end']<=0x01c20000
assert symbols['_pool_end']<=0x01c74000 and symbols['_rt_end']<=0x01c06000
assert not run('llvm-nm','--undefined-only',elf).strip()
image=bytearray()
for section,base in (('.text',start),('.ram_text',symbols['_rt_load']),('.data',symbols['_data_load'])):
    blobfile=out/(section[1:]+'.bin')
    run('llvm-objcopy','-O','binary','-j',section,elf,blobfile)
    blob=blobfile.read_bytes()
    assert base>=start+len(image) and base%4==0
    image.extend(b'\xff'*(base-start-len(image)));image.extend(blob)
image+=b'\xff'*(-len(image)%4)
assert image[:4]==bytes.fromhex('04818000')
rt=run('llvm-objdump','-d','-j','.ram_text',elf)
assert not re.search(r'\bcall\b',rt), 'flash-off code contains a call'
(out/'mini-maestro.bin').write_bytes(image)
pack.set_board('smk37')
pack.SDK=root/'assets'
asset_digests={'uboot.boot':'4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4',
               'cfg_tool.bin':'276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b',
               'cfg/eq_cfg_hw.bin':'41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d'}
for name,digest in asset_digests.items():
    assert hashlib.sha256(pack.sdk_file(name)).hexdigest()==digest
ota=(root/'assets/elite-ota.bin').read_bytes()
assert hashlib.sha256(ota).hexdigest()=='32412771c579563e6fbf4979d41338bbc07ab79540afe4ddd172d993b65fbe7c'
assert len(image)<=pack.APP_SLOT
package=pack.ufw(pack.flash_image(image,pack.KEY),ota,product)
path=out/'Mini Maestro 0.5 - SMK-37 Elite.fwsc'
path.write_bytes(package)
print('Target:',product,'APP:',len(image),'Package:',len(package),'SHA-256:',hashlib.sha256(package).hexdigest())
