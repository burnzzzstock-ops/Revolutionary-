"""Build a clean Revolutionary Win64 candidate. No installer or network operations."""
import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import json
import os
import platform
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import uuid

from assets import check, read, validate
from manifest import create, sha, verify, write_json

HERE = Path(__file__).resolve().parent
GAME = "Revolutionary"
# These runtime assets are staged separately from the Blender kit receipt.
FULL_KIT_INPUTS = {
    "Campaign/alder_brook.jpg",
    "Campaign/company_13_24.jpg",
    "Campaign/company_portraits_sheet.jpg",
    "Campaign/refuge.jpg",
    "Campaign/doorstep.jpg", "Campaign/workday.jpg", "Campaign/care.jpg", "Campaign/yard.jpg",
    "Content/Revolutionary/Characters/AlderBrook/SK_RV_Civilian.uasset",
    "Content/Revolutionary/Characters/AlderBrook/SK_RV_EnochPike.uasset",
    "Content/Revolutionary/Characters/AlderBrook/SK_RV_ReubenFiske.uasset",
    "Content/Revolutionary/Landscape/M_RV_Furrow.uasset",
    "Content/Revolutionary/TimberYard/SM_RV_TimberYard.uasset",
    "Content/Revolutionary/TimberYard/SM_RV_YardFrame.uasset",
    "Content/Revolutionary/TimberYard/M_RV_TimberYard.uasset",
    "Content/Revolutionary/TimberYard/T_RV_TimberYard_BC.uasset",
    "Content/Revolutionary/TimberYard/T_RV_TimberYard_ORM.uasset",
    "Content/Revolutionary/Kit/Handcart_Bed/SM_Handcart_Bed.uasset",
    "Content/Revolutionary/Kit/Handcart_Load/SM_Handcart_Load.uasset",
    "Content/Revolutionary/Kit/Handcart_Wheel/SM_Handcart_Wheel.uasset",
    "Content/Revolutionary/Kit/TimberDwelling_Foundation/SM_TimberDwelling_Foundation.uasset",
    "Content/Revolutionary/Kit/TimberDwelling_Frame/SM_TimberDwelling_Frame.uasset",
    "Content/Revolutionary/Characters/Teamster/M_RV_Teamster.uasset",
    "Content/Revolutionary/Characters/Teamster/SM_RV_Teamster.uasset",
}


def arguments(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["plan", "check", "test", "package"])
    for arg in ("project", "engine", "run", "lease", "kit", "receipt"):
        parser.add_argument("--" + arg, type=Path, required=arg not in ("kit", "receipt"))
    parser.add_argument("--config", choices=["Development", "Shipping"], default="Development")
    parser.add_argument("--filter", default=GAME)
    parser.add_argument("--jobs", type=int, choices=range(1, 9), default=2)
    opts = parser.parse_args(argv)
    for key, path in vars(opts).items():
        if isinstance(path, Path):
            check(path.is_absolute(), f"Supply an absolute path for --{key}")
            setattr(opts, key, path.resolve())
    for path in (opts.project, opts.engine, opts.run):
        check(re.fullmatch(r"[A-Za-z]:[\\/][\w .()\\/-]+", str(path)),
              f"Use a local drive and plain directory names: {path}")
    check(opts.project.name == GAME + ".uproject", "Expected Revolutionary.uproject")
    check(re.fullmatch(r"Revolutionary(?:\.[A-Za-z0-9_]+)*", opts.filter),
          "Use a project test prefix such as Revolutionary.Village")
    check(opts.lease.name == "gpu-production.lock" and opts.lease.parent.is_dir(),
          "Supply the shared work/gpu-production.lock path")
    check(not opts.receipt or opts.kit, "Supply --kit with --receipt")
    for root in (opts.project.parent, opts.engine, opts.kit):
        if root:
            check(not opts.run.is_relative_to(root) and not opts.lease.is_relative_to(root),
                  f"Keep output and lease outside {root}")
    return opts


def commands(o):
    eng = o.engine / "Engine"
    batch = eng / "Build/BatchFiles"
    editor = eng / "Binaries/Win64/UnrealEditor-Cmd.exe"
    project = o.run / GAME / o.project.name
    headless = [str(editor), str(project), "-unattended", "-nop4", "-nosplash", "-NullRHI", "-NoSaveConfig",
                "-nosound", "-stdout", "-FullStdOutLogOutput"]
    # A Zen instance can exit between the service handshake and editor startup.
    # Opt in to a second writable store only when the caller supplies a local path.
    ddc = "-DDC=(InstalledEnginePak,ZenLocal,Local(DeprecationWarning=false))"
    cooker = "-AdditionalCookerOptions=-SkipZenStore"
    if os.environ.get("UE-LocalDataCachePath", "").strip().lower() not in ("", "none"):
        headless.append(ddc)
        cooker += " " + ddc
    # This Windows package shares its host with other interactive projects.
    # Bound both UBT calls locally. Avoid changes to engine or user config.
    lanes = ["-NoUBA", f"-MaxParallelActions={getattr(o, 'jobs', 2)}"]
    return {
        "build-editor": [str(batch / "Build.bat"), GAME + "Editor", "Win64", "Development",
                         f"-Project={project}", "-WaitMutex", "-NoHotReloadFromIDE", *lanes],
        "validate": [*headless, "-run=DataValidation"],
        "tests": [*headless, f"-ExecCmds=Automation RunTest {o.filter};Quit",
                  f"-ReportExportPath={o.run / 'automation'}"],
        "package": [str(batch / "RunUAT.bat"), "BuildCookRun", f"-project={project}",
                    "-noP4", "-unattended", "-utf8output", "-platform=Win64",
                    "-ubtargs=" + " ".join(lanes),
                    f"-clientconfig={o.config}", "-build", "-cook", "-stage", "-pak",
                    # Keep the cooked payload beside this snapshot. A separate UnrealPak
                    # process can attach to a different local Zen instance during handoff.
                    cooker,
                    "-iostore", "-package", "-prereqs", "-archive", "-nodebuginfo",
                    f"-archivedirectory={o.run / 'archive'}"],
    }


def windows_tools():
    base = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"))
    vswhere = base / "Microsoft Visual Studio/Installer/vswhere.exe"
    cl = shutil.which("cl.exe")
    if not cl and vswhere.is_file():
        result = subprocess.run([str(vswhere), "-latest", "-products", "*", "-requires",
                                 "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-find",
                                 r"VC\Tools\MSVC\**\bin\Hostx64\x64\cl.exe", "-utf8"],
                                check=True, capture_output=True, encoding="utf-8")
        cl = next(iter(result.stdout.splitlines()), None)
    sdk = Path(os.environ.get("WindowsSdkDir", base / "Windows Kits/10"))
    versions = [p.name for p in (sdk / "Include").glob("10.*") if (p / "um/Windows.h").is_file()
                and (sdk / "Lib" / p.name / "um/x64/kernel32.lib").is_file()
                and (sdk / "bin" / p.name / "x64/rc.exe").is_file()]
    return {"msvc": cl, "windows_sdk_candidates": sorted(versions)}


def probe(o, steps):
    root = o.project.parent
    tools = windows_tools()
    problems = []
    for name, value in tools.items():
        if not value:
            problems.append(f"Missing {name}")
    tools["python"] = platform.python_version()
    tools["release_scripts"] = {p: sha(HERE / p) for p in (
        "release.py", "assets.py", "manifest.py", "Invoke-Release.ps1", "Verify-Release.ps1",
        "ReleaseSmoke.cpp", "RUNTIME-NOTICES.txt")}
    version = o.engine / "Engine/Build/Build.version"
    ini = root / "Config/DefaultEngine.ini"
    for path in [o.project, ini, root / "Source/Revolutionary.Target.cs",
                 root / "Source/RevolutionaryEditor.Target.cs", root / "Source/Revolutionary/Revolutionary.Build.cs",
                 version, *dict.fromkeys(Path(row[0]) for row in steps.values())]:
        if not path.is_file():
            problems.append(f"Missing {path}")
    if version.is_file():
        info = read(version)
        tools["engine"] = info
        if (info["MajorVersion"], info["MinorVersion"]) != (5, 9):
            problems.append("Expected Unreal 5.9")
    if o.project.is_file():
        desc = read(o.project)
        if desc.get("EngineAssociation") != "5.9" or not any(
                m["Name"] == GAME and m["Type"] == "Runtime" for m in desc.get("Modules", [])):
            problems.append("Expected UE 5.9 and Revolutionary runtime module")
    if ini.is_file():
        line = re.search(r'(?im)^[ \t]*GameDefaultMap\s*=\s*"?(/(?:Game|Engine)/[\w/]+)(?:\.\w+)?"?[ \t]*\r?$',
                         ini.read_text(encoding="utf-8-sig"))
        if line:
            tools["default_map"] = line[1]
            _, mount, rel = line[1].split("/", 2)
            content = (root if mount == "Game" else o.engine / "Engine") / "Content"
            if not (content / (rel + ".umap")).is_file():
                problems.append(f"Missing default map {line[1]}")
        else:
            problems.append("Expected explicit /Game or /Engine GameDefaultMap")
    tools["free_GiB_run_drive"] = round(shutil.disk_usage(o.run).free / 2**30, 2)
    return dict(tools=tools, problems=problems)


@contextmanager
def lease(path):
    token = json.dumps(dict(owner="release", pid=os.getpid(), token=uuid.uuid4().hex,
                            started=datetime.now(timezone.utc).isoformat()))
    try:
        with path.open("x", encoding="utf-8") as file:
            file.write(token)
    except FileExistsError:
        raise ValueError(f"GPU busy. Leave existing lease untouched: {path}") from None
    try:
        yield
    finally:
        if path.exists() and path.read_text(encoding="utf-8") == token:
            path.unlink()


def invoke(run, name, cmd):
    print(f"Starting {name}, see {run / (name + '.log')}", flush=True)
    if name == "tests":
        # Unreal parses the raw Windows command line. Quote only the option values.
        cmd = subprocess.list2cmdline(cmd[:-2]) + " " + " ".join(
            key + '="' + value + '"' for key, value in (v.split("=", 1) for v in cmd[-2:]))
    with (run / (name + ".log")).open("xb") as log:
        subprocess.run(cmd, cwd=run, stdout=log, stderr=subprocess.STDOUT, check=True)


def test_results(path, prefix):
    report = read(path)
    rows = report["tests"]
    smoke = "Revolutionary.Release.VillageRoundTrip"
    if prefix == smoke or smoke.startswith(prefix + "."):
        check(any(t.get("fullTestPath") == smoke for t in rows), "Release smoke did not run")
    check(rows and not any(report.get(k, 0) for k in ("failed", "notRun", "inProcess"))
          and len(rows) == report["succeeded"] + report.get("succeededWithWarnings", 0)
          and all(row["state"] in ("Success", "SuccessWithWarnings") and not row.get("errors", 0)
                  and (row["fullTestPath"] == prefix or row["fullTestPath"].startswith(prefix + "."))
                  for row in rows), "Automation report empty, failed, incomplete or wrong filter")
    return len(rows)


def check_prerequisites(game, engine=None):
    relative = Path("Engine/Extras/Redist/en-us")
    source = (engine if engine is not None else game) / relative
    legacy = "UEPrereqSetup_x64.exe"
    names = [legacy] if (source / legacy).is_file() else ["vc_redist.x64.exe", "vc_redist.arm64.exe"]
    # UE 5.9 stages both VC runtimes; GameInput is a separate project opt-in.
    if (game / relative / "GameInputRedist.msi").exists():
        names.append("GameInputRedist.msi")
    rows = []
    for name in names:
        staged = game / relative / name
        check(staged.is_file() and staged.stat().st_size > 0, f"Missing UE prerequisite: {name}")
        digest = sha(staged)
        if engine is not None:
            original = source / name
            check(original.is_file() and sha(original) == digest,
                  f"UE prerequisite differs from selected engine: {name}")
        rows.append(dict(path=(relative / name).as_posix(), bytes=staged.stat().st_size, sha256=digest))
    return rows


def check_archive(archive, config, engine=None, *, write_notices=True):
    game = archive / "Windows"
    binary = GAME if config == "Development" else GAME + "-Win64-Shipping"
    for exe in (game / "Revolutionary.exe", game / "Revolutionary/Binaries/Win64" / (binary + ".exe")):
        with exe.open("rb") as stream:
            check(stream.read(2) == b"MZ", f"Invalid PE file: {exe}")
            stream.seek(60)
            stream.seek(struct.unpack("<I", stream.read(4))[0])
            check(stream.read(6) == b"PE\0\0\x64\x86", f"Expected x64 executable: {exe}")
    prereqs = check_prerequisites(game, engine)
    paks = game / "Revolutionary/Content/Paks"
    check(any(all((paks / (pak.stem + ext)).is_file() and (paks / (pak.stem + ext)).stat().st_size
                  for ext in (".pak", ".utoc", ".ucas")) for pak in paks.glob("*.pak")),
          "Missing a cooked pak with its IoStore pair")
    if write_notices:
        notice = game / "RUNTIME-NOTICES.txt"
        expected = (HERE / "RUNTIME-NOTICES.txt").read_bytes()
        if notice.exists():
            check(notice.read_bytes() == expected, "Different runtime notices already present")
        else:
            with notice.open("xb") as target:
                target.write(expected)
    return prereqs


def main(o):
    run = o.run
    run.mkdir(parents=True, exist_ok=False)
    steps = commands(o)
    write_json(run / "commands.json", steps)
    status = probe(o, steps)
    write_json(run / "preflight.json", status)
    for issue in status["problems"]:
        print(issue)
    if o.action == "plan":
        print("Plan only. No engine commands executed.", run)
        return
    check(not status["problems"], "Resolve preflight problems before proceeding")
    src = o.project.parent
    snap = run / GAME
    sources = create(src, run / "input.json", "source")
    if o.kit:
        art = validate(o.kit, receipt=o.receipt, project=src)
        write_json(run / "kit.json", art)
        check(o.receipt or o.action == "check", "Test and Package require a kit import receipt with KitDir")
        if o.action == "package":
            check(art["destination"] == "Kit" and len(art["imported"]) == art["assets"],
                  "For a full kit package import every mesh to the normal Kit destination")
            missing = FULL_KIT_INPUTS.difference(row["path"] for row in sources["files"])
            check(not missing, "Missing full kit package inputs: " + ", ".join(sorted(missing)))
    if o.action == "check":
        print("Input checks complete. No engine commands executed.")
        return
    with lease(o.lease):
        for row in sources["files"]:
            dest = snap / row["path"]
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src / row["path"], dest)
        verify(snap, run / "input.json", "source")
        # The smoke belongs only in the isolated build. Never replace an owner's test.
        smoke = snap / "Source/Revolutionary/Tests/ReleaseSmoke.cpp"
        smoke.parent.mkdir(parents=True, exist_ok=True)
        if smoke.exists():
            check(sha(smoke) == sha(HERE / "ReleaseSmoke.cpp"), "Different ReleaseSmoke.cpp in project")
        else:
            with smoke.open("xb") as target:
                target.write((HERE / "ReleaseSmoke.cpp").read_bytes())
        create(snap, run / "source.json", "source")
        for step in ("build-editor", "validate", "tests"):
            invoke(run, step, steps[step])
        count = test_results(run / "automation/index.json", o.filter)
        print(f"{count} Unreal automation tests passed")
        if o.action == "package":
            invoke(run, "package", steps["package"])
            check_archive(run / "archive", o.config, o.engine)
        verify(snap, run / "source.json", "source")
    if o.action == "package":
        dest = run / "artifact.json"
        create(run / "archive", dest, "artifact")
        verify(run / "archive", dest, "artifact")
    evidence = ["input.json", "source.json", "commands.json", "preflight.json", "automation/index.json"]
    if o.kit:
        evidence += ["kit.json"]
    if o.action == "package":
        evidence += ["artifact.json"]
    write_json(run / "complete.json", dict(action=o.action, configuration=o.config,
               tests=count, filter=o.filter, kit_checked=bool(o.kit),
               runtime_checked=False, sha256={p: sha(run / p) for p in evidence}))
    print(f"Complete. Retain this SHA256 separately: {sha(run / 'complete.json')}")


if __name__ == "__main__":
    try:
        main(arguments())
    except (OSError, ValueError, KeyError, TypeError, struct.error, subprocess.CalledProcessError) as error:
        sys.exit(f"ERROR: {error}")
