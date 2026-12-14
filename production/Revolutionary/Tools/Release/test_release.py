"""Offline release tests. UE programs are replaced with fixtures and are never started."""
import contextlib
import io
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import assets
import manifest
import release as r


def put(path, value=b"fixture"):
    path.parent.mkdir(parents=True, exist_ok=True)
    if isinstance(value, dict):
        value = json.dumps(value).encode()
    path.write_bytes(value)


def report():
    return dict(succeeded=1, failed=0, tests=[
        dict(state="Success", fullTestPath="Revolutionary.Release.VillageRoundTrip")])


def fake_archive(archive, shipping=False):
    root = archive / "Windows"
    pe = b"MZ" + bytes(58) + struct.pack("<I", 64) + b"PE\0\0\x64\x86"
    put(root / "Revolutionary.exe", pe)
    name = "Revolutionary-Win64-Shipping.exe" if shipping else "Revolutionary.exe"
    put(root / "Revolutionary/Binaries/Win64" / name, pe)
    put(root / "Engine/Extras/Redist/en-us/UEPrereqSetup_x64.exe")
    for ext in ("pak", "utoc", "ucas"):
        put(root / ("Revolutionary/Content/Paks/rev." + ext))


class Offline(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="release checks ", dir=Path.cwd())
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.data = self.root / "data"
        self.run_dir = self.root / "run"
        self.lease = self.root / "gpu-production.lock"
        self.engine = self.root / "Epic Games/UE_5.9"
        self.project = self.data / "Revolutionary.uproject"
        self.opts = r.arguments(["package", "--project", str(self.project), "--engine",
                                str(self.engine), "--run", str(self.run_dir), "--lease", str(self.lease)])
        put(self.project, dict(EngineAssociation="5.9", Modules=[dict(Name=r.GAME, Type="Runtime")]))
        put(self.data / "Config/DefaultEngine.ini", b"GameDefaultMap=/Game/Village.Village\r\n")
        for path in ("Source/Revolutionary.Target.cs", "Source/RevolutionaryEditor.Target.cs",
                     "Source/Revolutionary/Revolutionary.Build.cs", "Content/Village.umap"):
            put(self.data / path)
        put(self.engine / "Engine/Build/Build.version", dict(MajorVersion=5, MinorVersion=9))
        put(self.engine / "Engine/Extras/Redist/en-us/UEPrereqSetup_x64.exe")
        for cmd in r.commands(self.opts).values():
            put(Path(cmd[0]))
        fake = patch.object(r, "windows_tools", return_value={"msvc": "fixture", "windows_sdk_candidates": ["test"]})
        fake.start()
        self.addCleanup(fake.stop)
        quiet = contextlib.redirect_stdout(io.StringIO())
        quiet.__enter__()
        self.addCleanup(quiet.__exit__, None, None, None)

    def test_secondary_local_store_is_opt_in(self):
        for value, enabled in (("", False), ("None", False), (str(self.root / "cache"), True)):
            with self.subTest(path=value), patch.dict(os.environ, {"UE-LocalDataCachePath": value}):
                steps = r.commands(self.opts)
                for name in ("validate", "tests", "package"):
                    args = " ".join(steps[name])
                    self.assertEqual("-DDC=(InstalledEnginePak,ZenLocal,Local(" in args, enabled)
                self.assertIn("-SkipZenStore", " ".join(steps["package"]))
                self.assertTrue(steps["tests"][-2].startswith("-ExecCmds="))
                self.assertTrue(steps["tests"][-1].startswith("-ReportExportPath="))

    def test_inventory_and_exclusions(self):
        dest = self.root / "source.json"
        put(self.data / "Saved/SaveGames/do-not-copy.sav")
        put(self.data / "Intermediate/a.tmp")
        put(self.data / "Preview/Generated/LocalCheck.exe")
        put(self.data / "Tests/build/DeskJournal.exe")
        manifest.create(self.data, dest, "source")
        self.assertEqual(len(assets.read(dest)["files"]), 6)
        manifest.verify(self.data, dest, "source", manifest.sha(dest))
        with self.assertRaises(ValueError):
            manifest.verify(self.data, dest, "source", "0" * 64)
        with self.assertRaises(FileExistsError):
            manifest.create(self.data, dest, "source")
        with self.assertRaises(ValueError):
            manifest.create(self.data, self.data / "bad.json", "artifact")

    def test_changed_missing_extra(self):
        dest = self.root / "artifact.json"
        manifest.create(self.data, dest, "artifact")
        path = self.data / "Content/Village.umap"
        for event in ("changed", "missing", "extra"):
            if event == "changed":
                put(path, b"changed")
            elif event == "missing":
                path.unlink()
            else:
                put(path)
                put(self.data / "extra.dll")
            with self.subTest(event=event), self.assertRaises(ValueError):
                manifest.verify(self.data, dest, "artifact")

    def test_lfs_pointer_and_empty(self):
        for path in ("Content/Village.umap", "Campaign/refuge.jpg", "Campaign/preview.JPEG"):
            for value in (b"version https://git-lfs.github.com/spec/v1", b""):
                put(self.data / path, value)
                with self.subTest(path=path, value=value), self.assertRaisesRegex(ValueError, path):
                    manifest.inventory(self.data, "source")
            put(self.data / path)

    def test_kit_inputs_only_required_for_package(self):
        self.opts.kit = self.root / "kit"
        self.opts.receipt = self.root / "receipt.json"
        art = dict(destination="Kit", assets=1, imported=["fixture"])
        with patch.object(r, "validate", return_value=art), patch.object(r, "invoke") as invoke:
            for action in ("plan", "check"):
                self.opts.action = action
                self.opts.run = self.root / action
                r.main(self.opts)
            invoke.assert_not_called()
            self.opts.action = "package"
            driver = "Content/Revolutionary/Characters/Teamster/"
            inputs = ("Campaign/alder_brook.jpg", "Campaign/company_13_24.jpg",
                      "Campaign/company_portraits_sheet.jpg", "Campaign/refuge.jpg", "Campaign/doorstep.jpg", "Campaign/workday.jpg", "Campaign/care.jpg", "Campaign/yard.jpg",
                      "Content/Revolutionary/Characters/AlderBrook/SK_RV_Civilian.uasset",
                      "Content/Revolutionary/Characters/AlderBrook/SK_RV_EnochPike.uasset",
                      "Content/Revolutionary/Characters/AlderBrook/SK_RV_ReubenFiske.uasset",
                      "Content/Revolutionary/Landscape/M_RV_Furrow.uasset",
                      "Content/Revolutionary/TimberYard/SM_RV_TimberYard.uasset",
                      "Content/Revolutionary/TimberYard/SM_RV_YardFrame.uasset",
                      "Content/Revolutionary/TimberYard/M_RV_TimberYard.uasset",
                      "Content/Revolutionary/TimberYard/T_RV_TimberYard_BC.uasset",
                      "Content/Revolutionary/TimberYard/T_RV_TimberYard_ORM.uasset",
                      driver + "M_RV_Teamster.uasset", driver + "SM_RV_Teamster.uasset",
                      "Content/Revolutionary/Kit/Handcart_Bed/SM_Handcart_Bed.uasset",
                      "Content/Revolutionary/Kit/Handcart_Load/SM_Handcart_Load.uasset",
                      "Content/Revolutionary/Kit/Handcart_Wheel/SM_Handcart_Wheel.uasset",
                      "Content/Revolutionary/Kit/TimberDwelling_Foundation/SM_TimberDwelling_Foundation.uasset",
                      "Content/Revolutionary/Kit/TimberDwelling_Frame/SM_TimberDwelling_Frame.uasset")
            for path in inputs:
                put(self.data / path)
            for i, path in enumerate(inputs):
                self.opts.run = self.root / f"missing-{i}"
                (self.data / path).unlink()
                with self.subTest(path=path), self.assertRaisesRegex(ValueError, path):
                    r.main(self.opts)
                put(self.data / path)
            invoke.assert_not_called()
            self.opts.run = self.run_dir
            def staged(run, step, cmd):
                if step == "tests":
                    put(run / "automation/index.json", report())
                if step == "package":
                    fake_archive(run / "archive")
            invoke.side_effect = staged
            r.main(self.opts)
            self.assertTrue(assets.read(self.run_dir / "complete.json")["kit_checked"])
            for path in inputs:
                self.assertEqual((self.run_dir / r.GAME / path).read_bytes(), b"fixture")

    def test_lease_does_not_steal(self):
        put(self.lease, b"other")
        with self.assertRaises(ValueError), r.lease(self.lease):
            self.fail()
        self.assertEqual(self.lease.read_bytes(), b"other")

    def test_reject_reports(self):
        path = self.root / "report.json"
        for override in (dict(failed=1), dict(tests=[]), dict(notRun=1),
                         dict(tests=[dict(state="Success", fullTestPath="Other")]),
                         dict(tests=[dict(state="Skipped", fullTestPath=r.GAME)])):
            put(path, report() | override)
            with self.assertRaises(ValueError):
                r.test_results(path, r.GAME)

    def test_failure_stops_before_uat(self):
        with patch.object(r, "invoke", side_effect=[None, subprocess.CalledProcessError(1, "dummy")]) as invoke:
            with self.assertRaises(subprocess.CalledProcessError):
                r.main(self.opts)
        self.assertEqual(invoke.call_count, 2)
        self.assertFalse(self.lease.exists())
        self.assertFalse((self.run_dir / "complete.json").exists())

    def test_reject_missing_map(self):
        (self.data / "Content/Village.umap").unlink()
        with patch.object(r, "invoke") as invoke, self.assertRaises(ValueError):
            r.main(self.opts)
        invoke.assert_not_called()

    def test_reject_missing_containers(self):
        fake_archive(self.run_dir, True)
        (self.run_dir / "Windows/Revolutionary/Content/Paks/rev.utoc").unlink()
        with self.assertRaises(ValueError):
            r.check_archive(self.run_dir, "Shipping")

    def test_batch_argument_spaces(self):
        script = self.engine / "Engine/Build/BatchFiles/Build.bat"
        put(script, b"@echo off\r\necho [%~4]\r\nexit /b 0\r\n")
        cmd = r.commands(self.opts)["build-editor"]
        r.invoke(self.root, "probe", cmd)
        self.assertEqual((self.root / "probe.log").read_text().strip(), f"[{cmd[4]}]")

    def test_editor_quoting(self):
        with patch("subprocess.run") as execute:
            r.invoke(self.root, "tests", r.commands(self.opts)["tests"])
        cmd = execute.call_args.args[0]
        self.assertIn('-ExecCmds="Automation RunTest Revolutionary;Quit"', cmd)
        self.assertIn(f'-ReportExportPath="{self.run_dir / "automation"}"', cmd)

    @unittest.skipUnless(os.environ.get("REV_RELEASE_TEST_KIT"), "Set REV_RELEASE_TEST_KIT")
    def test_kit_receipt_fixture(self):
        kit = Path(os.environ["REV_RELEASE_TEST_KIT"])
        source = kit / "manifest.json"
        item = assets.read(source)["assets"][0]
        uid = item["id"]
        stem = f"Revolutionary/Kit/{uid}/SM_{uid}"
        mat = "Revolutionary/Kit/Atlas/M_RV_AlderBrook"
        row = dict(id=uid, triangles=[lod["triangles"] for lod in item["lods"]],
                   convex=len(item["lods"][0]["collision"]),
                   object=f"/Game/{stem}.SM_{uid}", material=f"/Game/{mat}.M_RV_AlderBrook")
        path = self.root / "receipt.json"
        stub = dict(engine="fixture", assets=[row], manifest_sha256=manifest.sha(source))
        put(path, stub)
        for name in (stem, mat):
            put(self.data / "Content" / (name + ".uasset"))
        self.assertEqual(assets.validate(kit, receipt=path, project=self.data)["imported"], [uid])
        put(path, stub | {"manifest_sha256": "0" * 64})
        with self.assertRaisesRegex(ValueError, "stale"):
            assets.validate(kit, receipt=path, project=self.data)

    def test_bad_png_crc(self):
        path = self.root / "bad.png"
        put(path, b"\x89PNG\r\n\x1a\n" + struct.pack(">I4s", 13, b"IHDR") + bytes(17))
        with self.assertRaisesRegex(ValueError, "checksum"):
            assets.png(path)

    def test_mock_package_and_powershell_verification(self):
        saves = ("Schemas/interrupted.sav", "Schemas/succession.sav")
        for save in saves:
            put(self.data / save)

        def fake(run, step, cmd):
            self.assertTrue(self.lease.is_file())
            if step == "tests":
                put(run / "automation/index.json", report())
            if step == "package":
                self.assertIn("-platform=Win64", cmd)
                self.assertIn("-prereqs", cmd)
                fake_archive(run / "archive")
        with patch.object(r, "invoke", side_effect=fake) as invoke:
            r.main(self.opts)
            self.assertEqual([a.args[1] for a in invoke.call_args_list],
                             ["build-editor", "validate", "tests", "package"])
            with self.assertRaises(FileExistsError):
                r.main(self.opts)
        self.assertFalse(self.lease.exists())
        digest = manifest.sha(self.run_dir / "complete.json")
        test = Path("Source/Revolutionary/Tests/ReleaseSmoke.cpp")
        self.assertFalse((self.data / test).exists())
        self.assertEqual(manifest.sha(self.run_dir / r.GAME / test), manifest.sha(r.HERE / test.name))
        for save in saves:
            self.assertEqual((self.run_dir / r.GAME / save).read_bytes(), b"fixture")
        manifest.verify(self.data, self.run_dir / "input.json", "source")
        manifest.verify(self.run_dir / r.GAME, self.run_dir / "source.json", "source")
        cmd = [shutil.which("pwsh.exe") or "powershell.exe", "-NoProfile", "-File",
               str(r.HERE / "Verify-Release.ps1"), "-RunDir", str(self.run_dir), "-ExpectedSha256", digest]
        result = subprocess.run(cmd, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        put(self.run_dir / "archive/unexpected.dll")
        self.assertNotEqual(subprocess.run(cmd, capture_output=True).returncode, 0)


if __name__ == "__main__":
    unittest.main(verbosity=2)
