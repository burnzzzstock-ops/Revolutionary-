"""Assemble the Windows trials and launchers, optionally including West Hollow.

Use only Test-Workforce.ps1 output from the matching package. The smoke journals
are disposable. Test-WarReplay.ps1 exercises both generations after extraction.
"""
import argparse
import hashlib
import json
import re
import shutil
import struct
import zlib
from pathlib import Path

TRIALS = {
    "War": ("War Council", "Council", (3, 3)),
    "Mill": ("Mill Road", "Mill", (2, 4)),
    "Harvest": ("Harvest", "Harvest", (5, 5)),
    "Orders": ("Orders", "Orders", (5, 6)),
    "Ridge": ("Orchard Ridge", "Ridge", (7, 7)),
    "Promise": ("The Second Visit", "Promise", (8, 8)),
    "Winter": ("A Winter Share", "Winter", (8, 9)),
}
PROJECT = Path(__file__).resolve().parents[1] / "production/Revolutionary"
FRESH = {
    "Try The Long Watch.cmd": ("LongWatch", "LongWatchTrial"),
    "Try Birch Road.cmd": ("BirchRun", "BirchTrial"),
}
# Each shortcut has a fallback chapter (A) and the main trial (B). The
# resolution presets must share the same profile and resume the same chapter.
BIRCH = b"ALDER11 BIRCH-1\n"
FORK = b"ALDER11 BIRCH-2\n"
RIDER = b"ALDER12 RIDER-1\n"
BROOK = b"ALDER13 BROOK-1\n"
SHORTCUTS = {
    "HollowTrial": ("West Hollow", (BIRCH, BIRCH)),
    "SawyerTrial": ("Sawyer at the Depot", (BIRCH, FORK)),
    "HuntTrial": ("The British Hunt", (BIRCH, FORK)),
    "ForkTrial": ("Sawyer at the Fork", (FORK, FORK)),
    "PatrolTrial": ("Sawyer on Patrol", (RIDER, RIDER)),
    "RiderTrial": ("Answer the Rider", (RIDER, RIDER)),
    "StandTrial": ("Hold the Clearing", (RIDER, BROOK)),
    "CareTrial": ("The Field Hospital", (BROOK, BROOK)),
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def inventory(folder):
    data = {}
    for entry in folder.rglob("*"):
        require(not entry.is_symlink(), f"Unexpected symlink {entry}")
        if entry.is_file():
            data[entry.relative_to(folder).as_posix()] = sha(entry)
    return data


def verify_build(build):
    receipt = json.loads((build / "complete.json").read_text(encoding="utf-8"))
    require(receipt["action"] == "package" and receipt["configuration"] == "Development"
            and receipt["kit_checked"] and receipt["tests"] == 9, "Incomplete development build")
    for file in ("input.json", "artifact.json", "source.json", "automation/index.json"):
        require(sha(build / file) == receipt["sha256"][file], f"Changed receipt for {file}")
    expected = json.loads((build / "artifact.json").read_text(encoding="utf-8"))["files"]
    require(inventory(build / "archive") == {item["path"]: item["sha256"] for item in expected},
            "Archive differs from the release manifest")
    return build / "archive/Windows"


def verify_smokes(results, run):
    # Two stage checks plus fourteen cross-process save and restore pairs.
    # Patrol and Birch journals exercise saves without seeding player profiles.
    checks = {"VillageSmoke": "SMOKE_PASS", "VillageCastSmoke": "CAST_PASS"}
    for mode in (*TRIALS, "Patrol", "Birch", "Yard", "Call", "Residents", "Home", "Work"):
        marker = "SHIFT" if mode == "Work" else mode.upper()
        for action in ("Save", "Restore"):
            checks[f"{mode}{action}={run.lower()}"] = f"{marker}_{action.upper()}_PASS"
    for name, marker in checks.items():
        text = (results / f"{name}.log").read_text(encoding="utf-8", errors="replace")
        require(f"REVOLUTIONARY_{marker}" in text, f"{name} did not pass")


def slots(results):
    paths = results / "User/Saved/SaveGames"
    keys = list(paths.glob("RevRidge_*_A.sav"))
    require(len(keys) == 1, "Use one isolated Test-Workforce result directory")
    run = keys[0].stem.split("_")[1]
    require(re.fullmatch("[A-F0-9]{32}", run), "Invalid test ID")
    verify_smokes(results, run)
    for mode, (title, folder, versions) in TRIALS.items():
        for generation, (letter, expected) in enumerate(zip("AB", versions), 1):
            raw = (paths / f"Rev{mode}_{run}_{letter}.sav").read_bytes()
            magic, version, gen, length, crc = struct.unpack_from("<4sIQII", raw)
            require((magic, version, gen, length, crc) ==
                    (b"RVSL", 1, generation, len(raw) - 24, zlib.crc32(raw[:20] + raw[24:])),
                    f"Invalid slot {mode} {letter}")
            require(raw[24:].startswith(f"ALDER{expected} ".encode()), f"Unexpected chapter {mode} {letter}")
            yield title, folder + "Trial", letter, raw


def shortcut_slots(folder):
    for profile, (title, chapters) in SHORTCUTS.items():
        for generation, (letter, chapter) in enumerate(zip("AB", chapters), 1):
            raw = (folder / profile / "Saved/SaveGames" / f"Revolutionary_Workforce_v1_{letter}.sav").read_bytes()
            expected = (b"RVSL", 1, generation, len(raw) - 24, zlib.crc32(raw[:20] + raw[24:]))
            require(struct.unpack_from("<4sIQII", raw) == expected and raw[24:].startswith(chapter),
                    f"Corrupt {profile} slot {letter}")
            yield title, profile, letter, raw


def assemble(build, results, target, shortcuts=None):
    require(not target.exists(), "Choose a fresh destination")
    require(not target.is_relative_to(build) and not target.is_relative_to(results),
            "Choose a destination outside the build and smoke profiles")
    game = verify_build(build)
    records = list(slots(results))
    if shortcuts:
        records.extend(shortcut_slots(shortcuts))
    release = PROJECT / "Tools/Release"
    template = (release / "Play 1440p.cmd").read_text(encoding="ascii")
    require(template.count(" -d3d12") == 1 and template.count('start ""') == 1,
            "Unexpected launcher template")
    fresh_scripts = {}
    for name, (flag, profile) in FRESH.items():
        script = (release / name).read_text(encoding="ascii")
        require(script == template.replace(" -d3d12", f' -{flag} -UserDir="%~dp0{profile}" -d3d12'),
                f"{name} must use the 1440p preset and an isolated profile")
        fresh_scripts[name] = script
    shutil.copytree(game, target)
    shutil.copyfile(PROJECT / "PLAY-WINDOWS.md", target / "PLAY.md")
    for name, script in fresh_scripts.items():
        (target / name).write_text(script, encoding="ascii", newline="\r\n")
    for preset in ("1440p", "4K", "4K Ultra"):
        name = f"Play {preset}.cmd"
        shutil.copyfile(release / name, target / name)
    for title, profile, letter, data in records:
        dest = target / profile / "Saved/SaveGames"
        dest.mkdir(parents=True, exist_ok=True)
        (dest / f"Revolutionary_Workforce_v1_{letter}.sav").write_bytes(data)
        if letter == "B":
            script = template.replace(" -d3d12", f' -UserDir="%~dp0{profile}" -d3d12')
            if profile in SHORTCUTS:
                script = script.replace(" -d3d12", " -ResumeTrial -d3d12")
            guard = f'if not exist "%~dp0{profile}\\Saved\\SaveGames\\Revolutionary_Workforce_v1_B.sav" exit /b 3'
            script = script.replace('start ""', guard + '\nstart ""')
            (target / f"Try {title}.cmd").write_text(script, encoding="ascii", newline="\r\n")
    # A player can change resolution without losing the state of the trial.
    ultra = (release / "Play 4K Ultra.cmd").read_text(encoding="ascii")
    require(ultra.count(" -d3d12") == 1 and " -VillageUltra " in ultra, "Unexpected 4K preset")
    for title in ("Birch Road", *(title for title, _ in SHORTCUTS.values())):
        original = target / f"Try {title}.cmd"
        if not original.exists():
            continue
        low = original.read_text(encoding="ascii")
        graphics = template[template.index(" -d3d12"):]
        require(low.endswith(graphics), f"Unexpected preset on {title}")
        high = low[:-len(graphics)] + ultra[ultra.index(" -d3d12"):]
        (target / f"Try {title} 4K Ultra.cmd").write_text(high, encoding="ascii", newline="\r\n")
    print(f"Assembled {len(records)} disposable saves in {len(records) // 2} profiles plus a fresh Long Watch and Birch Road.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("build", "results", "target"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--shortcuts", type=Path, help="Fresh Test-WarReplay output for the eight scouting and household trials")
    args = parser.parse_args()
    assemble(args.build.resolve(), args.results.resolve(), args.target.resolve(), args.shortcuts)
