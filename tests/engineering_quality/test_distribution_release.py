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
class R2RetentionTests(unittest.TestCase):
 def test_max_12_versions_and_two_stable_are_protected(self):
  sys.path.insert(0,str((ROOT/"tools/release").resolve()))
  import r2_retention
  keys=[]
  for v in range(1,15): keys.append(f"artifacts/apk/beta/{v}/postlain-{v}.apk")
  keys += ["artifacts/apk/stable/1/postlain-s1.apk","artifacts/apk/stable/2/postlain-s2.apk"]
  out=r2_retention.plan(keys,12,2)
  self.assertIn(1,out["kept_versions"]);self.assertIn(2,out["kept_versions"])
  self.assertNotIn("artifacts/apk/stable/1/postlain-s1.apk",out["delete"])
  self.assertNotIn("artifacts/apk/stable/2/postlain-s2.apk",out["delete"])
  self.assertIn("artifacts/apk/beta/3/postlain-3.apk",out["delete"])
 def test_legacy_paths_are_ignored(self):
  sys.path.insert(0,str((ROOT/"tools/release").resolve()))
  import r2_retention
  self.assertEqual([],r2_retention.plan(["android/preview/old.apk","latest/android.json"],12,2)["delete"])
if __name__=="__main__":unittest.main()
