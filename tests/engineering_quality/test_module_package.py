import hashlib,json,pathlib,subprocess,tempfile,unittest,zipfile
class ModulePackageTest(unittest.TestCase):
 def test_deterministic_and_manifest_root(self):
  root=pathlib.Path(__file__).resolve().parents[2]
  with tempfile.TemporaryDirectory() as d:
   d=pathlib.Path(d);m=d/"m";m.mkdir();(m/"asset.bin").write_bytes(b"abc")
   sha=hashlib.sha256(b"abc").hexdigest();manifest={"id":"x","version":1,"contract_version":1,"package_format":1,"assets":[{"path":"asset.bin","type":"image","sha256":sha,"revision":1,"byte_size":3}]}
   (m/"x.json").write_text(json.dumps(manifest),encoding="utf-8")
   outs=[d/"a.plm",d/"b.plm"]
   for o in outs:subprocess.run(["python3",str(root/"tools/release/build_module_package.py"),"--manifest",str(m/"x.json"),"--module-dir",str(m),"--output",str(o)],check=True)
   self.assertEqual(outs[0].read_bytes(),outs[1].read_bytes())
   with zipfile.ZipFile(outs[0]) as z:self.assertEqual(sorted(z.namelist()),["asset.bin","manifest.json"])
 def test_rejects_declared_integrity_mismatch(self):
  root=pathlib.Path(__file__).resolve().parents[2]
  with tempfile.TemporaryDirectory() as d:
   d=pathlib.Path(d);m=d/"m";m.mkdir();(m/"asset.bin").write_bytes(b"abc")
   manifest={"id":"x","version":1,"contract_version":1,"package_format":1,"assets":[{"path":"asset.bin","type":"image","sha256":"0"*64,"revision":1,"byte_size":3}]}
   (m/"x.json").write_text(json.dumps(manifest),encoding="utf-8")
   r=subprocess.run(["python3",str(root/"tools/release/build_module_package.py"),"--manifest",str(m/"x.json"),"--module-dir",str(m),"--output",str(d/"bad.plm")])
   self.assertNotEqual(r.returncode,0)
 def test_startup_package_requires_new_host_release(self):
  root=pathlib.Path(__file__).resolve().parents[2]
  with tempfile.TemporaryDirectory() as d:
   d=pathlib.Path(d);m=d/"m";m.mkdir()
   manifest={"id":"postlain.startup","version":18,"schema":"postlain.startup.v1","contract_version":1,"host_abi":{"major":1,"minimum_minor":0},"minimum_foundation_release":141}
   path=m/"postlain.startup.json";path.write_text(json.dumps(manifest),encoding="utf-8")
   r=subprocess.run(["python3",str(root/"tools/release/build_module_package.py"),"--manifest",str(path),"--module-dir",str(m),"--output",str(d/"bad.plm")],capture_output=True)
   self.assertNotEqual(r.returncode,0)
   self.assertIn(b"Foundation 141",r.stderr)
   manifest["minimum_foundation_release"]=True
   path.write_text(json.dumps(manifest),encoding="utf-8")
   r=subprocess.run(["python3",str(root/"tools/release/build_module_package.py"),"--manifest",str(path),"--module-dir",str(m),"--output",str(d/"bad.plm")],capture_output=True)
   self.assertNotEqual(r.returncode,0)
   manifest["minimum_foundation_release"]=142
   path.write_text(json.dumps(manifest),encoding="utf-8")
   subprocess.run(["python3",str(root/"tools/release/build_module_package.py"),"--manifest",str(path),"--module-dir",str(m),"--output",str(d/"startup.plm")],check=True)
   with zipfile.ZipFile(d/"startup.plm") as z:
    packaged=json.loads(z.read("manifest.json"))
   self.assertEqual(packaged["minimum_foundation_release"],142)
if __name__=="__main__":unittest.main()
