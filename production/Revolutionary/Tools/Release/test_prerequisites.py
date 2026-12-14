import unittest,tempfile
from pathlib import Path
from unittest.mock import patch
import release
class Prerequisites(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(dir=Path.cwd());self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name);self.game=self.root/'game';self.engine=self.root/'engine';self.rel=Path('Engine/Extras/Redist/en-us')
    def put(self,name,value=b'valid'):
        for root in (self.game,self.engine):
            p=root/self.rel/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(value)
    def test_modern_pair(self):
        self.put('vc_redist.x64.exe');self.put('vc_redist.arm64.exe')
        self.assertEqual(len(release.check_prerequisites(self.game,self.engine)),2)
    def test_legacy(self):
        self.put('UEPrereqSetup_x64.exe')
        self.assertEqual(len(release.check_prerequisites(self.game,self.engine)),1)
    def test_missing_arm64(self):
        self.put('vc_redist.x64.exe')
        with self.assertRaisesRegex(ValueError,'vc_redist.arm64'):release.check_prerequisites(self.game,self.engine)
    def test_wrong_engine_bytes(self):
        self.put('vc_redist.x64.exe');self.put('vc_redist.arm64.exe')
        (self.game/self.rel/'vc_redist.x64.exe').write_bytes(b'wrong')
        with self.assertRaisesRegex(ValueError,'differs'):release.check_prerequisites(self.game,self.engine)
    def test_empty(self):
        self.put('UEPrereqSetup_x64.exe',b'')
        with self.assertRaisesRegex(ValueError,'Missing'):release.check_prerequisites(self.game,self.engine)
    def test_optional_gameinput(self):
        self.put('vc_redist.x64.exe');self.put('vc_redist.arm64.exe');self.put('GameInputRedist.msi')
        self.assertEqual(len(release.check_prerequisites(self.game,self.engine)),3)
    def test_unmatched_gameinput(self):
        self.put('UEPrereqSetup_x64.exe');self.put('GameInputRedist.msi')
        (self.engine/self.rel/'GameInputRedist.msi').unlink()
        with self.assertRaisesRegex(ValueError,'differs'):release.check_prerequisites(self.game,self.engine)
if __name__=='__main__':unittest.main(verbosity=2)
