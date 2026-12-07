import base64,json,subprocess,sys,tempfile,unittest
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
TOOL=ROOT/"tools/release/build_distribution_catalog.py"

class DistributionCatalogReleaseTests(unittest.TestCase):
 def test_signed_catalog_is_deterministic_and_verifiable(self):
  with tempfile.TemporaryDirectory() as td:
   d=Path(td); artifact=d/"app.apk";artifact.write_bytes(b"postlain-release-fixture")
   priv=d/"private.pem";pub=d/"public.pem";out=d/"catalog.json"
   subprocess.run(["openssl","genpkey","-algorithm","Ed25519","-out",str(priv)],check=True,capture_output=True)
   subprocess.run(["openssl","pkey","-in",str(priv),"-pubout","-out",str(pub)],check=True,capture_output=True)
   cmd=[sys.executable,str(TOOL),"--artifact",str(artifact),"--private-key",str(priv),"--public-key",str(pub),"--output",str(out),"--id","postlain.apk","--object-key","apk/stable/115/postlain.apk","--version","115"]
   subprocess.run(cmd,check=True,capture_output=True,text=True)
   first=out.read_bytes();e=json.loads(first)[0]
   self.assertEqual(e["kind"],2);self.assertEqual(e["channel"],1);self.assertEqual(len(e["sha256"]),64);self.assertEqual(len(base64.b64decode(e["signature"])),64)
   subprocess.run(cmd,check=True,capture_output=True,text=True);self.assertEqual(first,out.read_bytes())
   # The emitted signature must not verify after canonical payload tampering.
   e["version"]+=1
   sys.path.insert(0,str(TOOL.parent));import build_distribution_catalog as release
   with self.assertRaises(RuntimeError): release.verify(release.canonical(e),e["signature"],pub)
 def test_unsafe_object_key_fails_closed(self):
  with tempfile.TemporaryDirectory() as td:
   d=Path(td);a=d/"a";a.write_bytes(b"x");priv=d/"p";pub=d/"q";out=d/"o"
   subprocess.run(["openssl","genpkey","-algorithm","Ed25519","-out",str(priv)],check=True,capture_output=True)
   subprocess.run(["openssl","pkey","-in",str(priv),"-pubout","-out",str(pub)],check=True,capture_output=True)
   p=subprocess.run([sys.executable,str(TOOL),"--artifact",str(a),"--private-key",str(priv),"--public-key",str(pub),"--output",str(out),"--id","x","--object-key","../escape","--version","1"],capture_output=True,text=True)
   self.assertNotEqual(p.returncode,0);self.assertFalse(out.exists())
if __name__=="__main__":unittest.main()
