#!/usr/bin/env python3
import argparse,hashlib,json,pathlib,zipfile

def fail(msg): raise SystemExit(msg)
def main():
 p=argparse.ArgumentParser();p.add_argument("--manifest",required=True);p.add_argument("--module-dir",required=True);p.add_argument("--output",required=True);a=p.parse_args()
 root=pathlib.Path(a.module_dir).resolve(); manifest=pathlib.Path(a.manifest).resolve()
 data=json.loads(manifest.read_text(encoding="utf-8"))
 if data.get("package_format",1)!=1: fail("unsupported package_format")
 if not isinstance(data.get("version"),int) or data["version"]<=0 or data.get("contract_version")!=1: fail("invalid module contract")
 if data.get("id")=="postlain.startup":
  host=data.get("host_abi",{})
  minimum=data.get("minimum_foundation_release")
  if data.get("schema")!="postlain.startup.v1" or type(data["version"]) is not int or data["version"]<18: fail("startup module requires the versioned host presentation contract")
  if not isinstance(host,dict) or type(host.get("major")) is not int or type(host.get("minimum_minor")) is not int or host["major"]!=1 or host["minimum_minor"]!=0: fail("unsupported startup host ABI")
  if type(minimum) is not int or minimum<142: fail("startup module is not compatible with Foundation 141")
 deps=data.get("dependencies",[])
 if not isinstance(deps,list) or len(deps)>64: fail("invalid dependencies")
 dep_ids=set()
 for d in deps:
  if not isinstance(d,dict) or not isinstance(d.get("id"),str) or not d["id"] or not isinstance(d.get("minimum_version"),int) or d["minimum_version"]<=0 or d["id"] in dep_ids or not isinstance(d.get("optional",False),bool): fail("invalid dependency")
  dep_ids.add(d["id"])
 budget=data.get("budget",{})
 if not isinstance(budget,dict): fail("invalid budget")
 for k,v in budget.items():
  if k not in {"ram_bytes","vram_bytes","storage_bytes","cpu_permille","gpu_permille","background_permille"} or not isinstance(v,int) or v<0 or (k.endswith("permille") and v>1000): fail("invalid budget")
 files=[("manifest.json",manifest)]; seen={"manifest.json"}
 for x in data.get("assets",[]):
  rel=x.get("path"); sha=str(x.get("sha256","")).lower(); size=x.get("byte_size")
  if not isinstance(rel,str) or not rel or len(rel)>256 or rel.startswith("/") or rel.endswith("/") or ".." in rel or "\\" in rel or ":" in rel: fail("unsafe asset path")
  src=(root/rel).resolve()
  if root not in src.parents or not src.is_file() or src.is_symlink(): fail("unsafe or missing asset: "+rel)
  raw=src.read_bytes(); actual=hashlib.sha256(raw).hexdigest()
  if not isinstance(size,int) or size<=0 or size!=len(raw): fail("asset byte_size mismatch: "+rel)
  if len(sha)!=64 or actual!=sha: fail("asset sha256 mismatch: "+rel)
  if rel in seen: fail("duplicate package path")
  seen.add(rel);files.append((rel,src))
 out=pathlib.Path(a.output);out.parent.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(out,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for name,src in sorted(files):
   info=zipfile.ZipInfo(name,(1980,1,1,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16
   z.writestr(info,src.read_bytes())
if __name__=="__main__":main()
