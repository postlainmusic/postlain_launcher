#!/usr/bin/env python3
import argparse,json,re
from pathlib import Path
P=re.compile(r"^artifacts/apk/(stable|beta|experimental)/(\\d+)/[^/]+\\.apk$")
def plan(keys,max_versions=12,protect_stable=2):
 rows=[]
 for key in keys:
  m=P.match(key)
  if m: rows.append((int(m.group(2)),m.group(1),key))
 versions=sorted({v for v,_,_ in rows},reverse=True)
 keep=set(versions[:max_versions])
 stable=sorted({v for v,c,_ in rows if c=="stable"},reverse=True)[:protect_stable]
 keep.update(stable)
 delete=sorted(k for v,_,k in rows if v not in keep)
 return {"versions":versions,"protected_stable":stable,"kept_versions":sorted(keep,reverse=True),"delete":delete}
def main():
 p=argparse.ArgumentParser();p.add_argument("--objects",required=True);p.add_argument("--max-versions",type=int,default=12);p.add_argument("--protect-stable",type=int,default=2);p.add_argument("--delete-list",required=True);p.add_argument("--summary",required=True);a=p.parse_args()
 raw=json.loads(Path(a.objects).read_text())
 objs=raw.get("objects",raw.get("result",raw)) if isinstance(raw,dict) else raw
 keys=[x.get("key","") if isinstance(x,dict) else str(x) for x in objs]
 out=plan(keys,a.max_versions,a.protect_stable)
 Path(a.delete_list).write_text("".join(x+"\\n" for x in out["delete"]))
 Path(a.summary).write_text(json.dumps(out,indent=2,sort_keys=True)+"\\n")
if __name__=="__main__": main()
