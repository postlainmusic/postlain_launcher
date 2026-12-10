#!/usr/bin/env python3
import argparse,json,pathlib,zipfile
def main():
 p=argparse.ArgumentParser();p.add_argument("--manifest",required=True);p.add_argument("--module-dir",required=True);p.add_argument("--output",required=True);a=p.parse_args()
 root=pathlib.Path(a.module_dir).resolve(); manifest=pathlib.Path(a.manifest).resolve()
 data=json.loads(manifest.read_text(encoding="utf-8")); files=[("manifest.json",manifest)]
 for x in data.get("assets",[]): 
  rel=x["path"]; src=(root/rel).resolve()
  if root not in src.parents or not src.is_file(): raise SystemExit("unsafe or missing asset: "+rel)
  files.append((rel,src))
 names=[n for n,_ in files]
 if len(names)!=len(set(names)): raise SystemExit("duplicate package path")
 out=pathlib.Path(a.output);out.parent.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(out,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for name,src in sorted(files):
   info=zipfile.ZipInfo(name,(1980,1,1,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16
   z.writestr(info,src.read_bytes())
if __name__=="__main__":main()
