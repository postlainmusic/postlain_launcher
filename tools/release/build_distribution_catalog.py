#!/usr/bin/env python3
"""Build and verify a deterministic signed POSTLAIN distribution catalog."""
import argparse,base64,hashlib,json,re,subprocess,tempfile
from pathlib import Path

SAFE_ID=re.compile(r"^[A-Za-z0-9_.-]{1,128}$")
HEX64=re.compile(r"^[0-9a-f]{64}$")

def canonical(e):
    def field(k,v): return f"{k}={len(v.encode('utf-8'))}:{v}\n"
    def number(k,v): return f"{k}={int(v)}\n"
    return ("POSTLAIN-CATALOG-ENTRY-V1\n"+field("id",e["id"])+field("issuer",e["issuer"])+
      field("object_key",e["object_key"])+field("target_directory",e["target_directory"])+
      number("version",e["version"])+number("byte_size",e["byte_size"])+number("digest",e["digest"])+
      field("sha256",e["sha256"])+number("minimum_abi",e["minimum_abi"])+number("kind",e["kind"])+
      number("channel",e["channel"])+number("capabilities",e["capabilities"])+number("protected_brand_id",e["protected_brand_id"])).encode()

def validate(e):
    if not SAFE_ID.fullmatch(e["id"]) or not e["issuer"] or not e["object_key"] or ".." in e["object_key"] or e["object_key"].startswith("/"): raise ValueError("unsafe identity/path")
    if e["version"]<=0 or e["byte_size"]<=0 or e["digest"]<=0 or not HEX64.fullmatch(e["sha256"]): raise ValueError("invalid artifact facts")
    if e["minimum_abi"]<0 or e["kind"] not in (0,1,2) or e["channel"] not in (1,2,3) or e["capabilities"]<0 or e["protected_brand_id"]<0: raise ValueError("invalid policy")
    return e

def sign(payload,key):
    with tempfile.NamedTemporaryFile() as pf:
        pf.write(payload);pf.flush()
        p=subprocess.run(["openssl","pkeyutl","-sign","-rawin","-inkey",str(key),"-in",pf.name],capture_output=True,check=False)
    if p.returncode or len(p.stdout)!=64: raise RuntimeError("Ed25519 signing failed: "+p.stderr.decode(errors="replace")[:200])
    return base64.b64encode(p.stdout).decode()

def verify(payload,sig,key):
    with tempfile.NamedTemporaryFile() as pf, tempfile.NamedTemporaryFile() as sf:
        pf.write(payload);pf.flush();sf.write(base64.b64decode(sig,validate=True));sf.flush()
        p=subprocess.run(["openssl","pkeyutl","-verify","-rawin","-pubin","-inkey",str(key),"-sigfile",sf.name,"-in",pf.name],capture_output=True)
    if p.returncode: raise RuntimeError("signature self-check failed")

def main():
    a=argparse.ArgumentParser()
    a.add_argument("--artifact",type=Path,required=True);a.add_argument("--private-key",type=Path,required=True);a.add_argument("--public-key",type=Path,required=True);a.add_argument("--output",type=Path,required=True)
    a.add_argument("--id",required=True);a.add_argument("--issuer",default="postlain");a.add_argument("--object-key",required=True);a.add_argument("--target-directory",default="Updates")
    a.add_argument("--version",type=int,required=True);a.add_argument("--minimum-abi",type=int,default=1);a.add_argument("--kind",type=int,default=2);a.add_argument("--channel",type=int,choices=(1,2,3),default=1);a.add_argument("--capabilities",type=int,default=0);a.add_argument("--protected-brand-id",type=int,default=0)
    x=a.parse_args(); data=x.artifact.read_bytes(); sha=hashlib.sha256(data).hexdigest()
    # Legacy planning digest remains positive and deterministic; SHA-256 is the cryptographic authority.
    digest=int.from_bytes(hashlib.sha256(data).digest()[:8],"big") & 0x7fffffffffffffff or 1
    e=validate({"id":x.id,"issuer":x.issuer,"object_key":x.object_key,"target_directory":x.target_directory,"version":x.version,"byte_size":len(data),"digest":digest,"sha256":sha,"minimum_abi":x.minimum_abi,"kind":x.kind,"channel":x.channel,"capabilities":x.capabilities,"protected_brand_id":x.protected_brand_id})
    payload=canonical(e);e["signature"]=sign(payload,x.private_key);verify(payload,e["signature"],x.public_key)
    x.output.parent.mkdir(parents=True,exist_ok=True);x.output.write_text(json.dumps([e],separators=(",",":"),ensure_ascii=False)+"\n",encoding="utf-8")
    print(json.dumps({"artifact_sha256":sha,"object_key":x.object_key,"catalog":str(x.output)}))
if __name__=="__main__": main()
