#!/usr/bin/env python3
import argparse,json,re
from pathlib import Path

P=re.compile(r"^artifacts/apk/(stable|beta|experimental)/(\d+)/[^/]+\.apk$")

def plan(keys,max_versions=12,protect_stable=2):
 rows=[]
 for key in keys:
  m=P.match(key)
  if m: rows.append((int(m.group(2)),m.group(1),key))
 versions=sorted({v for v,_,_ in rows},reverse=True)
 stable=sorted({v for v,c,_ in rows if c=="stable"},reverse=True)[:protect_stable]

 # The retention ceiling is global, not "max_versions plus protected stable".
 # Reserve protected stable versions first, then fill remaining slots with the
 # newest versions regardless of channel. This keeps rollback safety without
 # silently exceeding the configured version budget.
 keep=set(stable)
 for version in versions:
  if len(keep)>=max_versions:
   break
  keep.add(version)

 delete=sorted(k for v,_,k in rows if v not in keep)
 return {
  "versions":versions,
  "protected_stable":stable,
  "kept_versions":sorted(keep,reverse=True),
  "delete":delete
 }

def main():
 p=argparse.ArgumentParser()
 p.add_argument("--objects",required=True)
 p.add_argument("--max-versions",type=int,default=12)
 p.add_argument("--protect-stable",type=int,default=2)
 p.add_argument("--delete-list",required=True)
 p.add_argument("--summary",required=True)
 a=p.parse_args()
 if a.max_versions<1:
  p.error("--max-versions must be >= 1")
 if a.protect_stable<0 or a.protect_stable>a.max_versions:
  p.error("--protect-stable must be between 0 and --max-versions")
 raw=json.loads(Path(a.objects).read_text())
 objs=raw.get("objects",raw.get("result",raw)) if isinstance(raw,dict) else raw
 keys=[x.get("key","") if isinstance(x,dict) else str(x) for x in objs]
 out=plan(keys,a.max_versions,a.protect_stable)
 Path(a.delete_list).write_text("".join(x+"\n" for x in out["delete"]))
 Path(a.summary).write_text(json.dumps(out,indent=2,sort_keys=True)+"\n")

if __name__=="__main__":
 main()
