"""Narrow source immutability regression checks; no Unreal processes."""
import json,tempfile,unittest
from pathlib import Path
import manifest

class ImmutableSource(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory(dir=Path.cwd());self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name)/'project';self.root.mkdir()
        self.put('Config/DefaultEngine.ini',b'[Engine]\nvalue=1\n')
    def put(self,rel,value=b'generated'):
        path=self.root/rel;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(value)
    def test_two_known_traces_are_outputs(self):
        before=manifest.inventory(self.root,'source')
        for name in ('CookerOpenOrder.log','EditorOpenOrder.log'):
            self.put('Build/Windows/FileOpenOrder/'+name)
        self.assertEqual(before,manifest.inventory(self.root,'source'))
        self.assertEqual(len(manifest.inventory(self.root,'artifact')['files']),3)
    def test_other_build_files_remain_inputs(self):
        before=manifest.inventory(self.root,'source')
        for rel in ('Build/Windows/FileOpenOrder/GameOpenOrder.log','Build/Windows/FileOpenOrder/EditorOpenOrder.log.ini','Build/Linux/FileOpenOrder/EditorOpenOrder.log'):
            with self.subTest(path=rel):
                self.put(rel)
                self.assertNotEqual(before,manifest.inventory(self.root,'source'))
                (self.root/rel).unlink()
    def test_config_mutation_still_fails_verification(self):
        record=Path(self.tmp.name)/'source.json'
        manifest.write_json(record,manifest.inventory(self.root,'source'))
        self.put('Config/DefaultEngine.ini',b'[Engine]\nvalue=changed\n')
        with self.assertRaisesRegex(ValueError,'Config/DefaultEngine.ini'):
            manifest.verify(self.root,record,'source')
    def test_generated_name_inside_config_is_not_ignored(self):
        before=manifest.inventory(self.root,'source')
        self.put('Config/EditorOpenOrder.log')
        self.assertNotEqual(before,manifest.inventory(self.root,'source'))
    def test_windows_only_plugin_choices_are_explicit(self):
        project=Path(__file__).resolve().parents[2]
        plugins=json.loads((project/'Revolutionary.uproject').read_text())['Plugins']
        self.assertEqual([p['Enabled'] for p in plugins if p['Name']=='EnhancedInput'],[True])
        self.assertEqual([p['Enabled'] for p in plugins if p['Name']=='AndroidFileServer'],[False])
    def test_input_upgrade_targets_already_selected(self):
        project=Path(__file__).resolve().parents[2]
        ini=(project/'Config/DefaultInput.ini').read_text().splitlines()
        self.assertEqual(ini.count('DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput'),1)
        self.assertEqual(ini.count('DefaultInputComponentClass=/Script/EnhancedInput.EnhancedInputComponent'),1)
        self.assertIn('bEnableMouseSmoothing=False',ini)
if __name__=='__main__':unittest.main(verbosity=2)
