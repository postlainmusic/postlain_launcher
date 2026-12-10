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
if __name__=="__main__":unittest.main()
