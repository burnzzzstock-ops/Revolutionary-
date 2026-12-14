"""Use python import_audio.py --check for a read-only preflight or run inside Unreal Editor."""
from pathlib import Path
import hashlib
import json
import sys
import wave

ROOT = Path(__file__).resolve().parent
DEST = "/Game/Revolutionary/Audio/Starter01"
COUNTS = dict(StepDirt=5, StepBoard=5, Cloth=4, ReloadRustle=3, ReloadClick=3,
              MusketDirect=3, MusketTail=3, MusketFull=3, Wagon=1, Village=1)


def require(ok, detail):
    if not ok:
        raise ValueError(detail)


def plan(root=ROOT):
    manifest = json.loads((root / 'bank.json').read_text(encoding='utf8'))
    require(manifest['version'] == 1 and manifest['rate'] == 48000, "Unsupported audio bank")
    expected = {(key, i) for key, count in COUNTS.items() for i in range(1, count + 1)}
    jobs = []
    for entry in manifest['waves']:
        group, index = entry['group'], entry['variant']
        require((group, index) in expected, "Unexpected or repeated wave")
        expected.remove((group, index))
        name = f"SW_RV_{group}_{index:02d}"
        loop = group in ('Wagon', 'Village')
        channels = 2 if group == 'Village' else 1
        require(entry['name'] == name and entry['file'] == f"Waves/{name}.wav" and
                entry['loop'] is loop and entry['channels'] == channels, name)
        source = root / entry['file']
        require(hashlib.sha256(source.read_bytes()).hexdigest() == entry['sha256'], f"Changed {source}")
        with wave.open(str(source), 'rb') as sound:
            require(sound.getframerate() == 48000 and sound.getsampwidth() == 2 and
                    sound.getnchannels() == channels and sound.getnframes() == entry['frames'] > 0,
                    f"PCM mismatch {name}")
        jobs.append((str(source), name, None if loop else 'SC_' + name[3:]))
    require(not expected, f"Missing {expected}")
    return jobs


def import_bank(ue, jobs):
    assets = ue.EditorAssetLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    waves, cues = DEST + '/Waves', DEST + '/Cues'
    targets = [waves + '/' + name for _, name, _ in jobs]
    targets.extend(cues + '/' + cue for _, _, cue in jobs if cue)
    conflicts = [path for path in targets if assets.does_asset_exist(path)]
    require(not conflicts, f"Occupied paths. Choose a fresh DEST before importing. {conflicts}")
    objects = []
    for src, name, cue_name in jobs:
        task = ue.AssetImportTask()
        for key, value in dict(filename=src, destination_path=waves, destination_name=name,
                               automated=True, replace_existing=False, save=False).items():
            task.set_editor_property(key, value)
        tools.import_asset_tasks([task])
        found = list(task.get_objects())
        require(len(found) == 1 and isinstance(found[0], ue.SoundWave), f"Failed importing {name}")
        sound = found[0]
        require(sound.get_path_name() == f"{waves}/{name}.{name}", f"Renamed {name}")
        sound.set_editor_property('looping', cue_name is None)
        require(bool(sound.get_editor_property('looping')) == (cue_name is None), name)
        objects.append(sound)
        if cue_name:
            factory = ue.SoundCueFactoryNew()
            factory.set_editor_property('initial_sound_waves', [sound])
            cue = tools.create_asset(cue_name, cues, ue.SoundCue, factory)
            require(isinstance(cue, ue.SoundCue) and cue.get_path_name() == f"{cues}/{cue_name}.{cue_name}",
                    f"Failed cue {cue_name}")
            cue.set_editor_property('volume_multiplier', 1.0)
            objects.append(cue)
    for obj in objects:
        require(assets.save_loaded_asset(obj, False), f"Could not save {obj.get_path_name()}")
    require(all(assets.does_asset_exist(p) for p in targets), "Missing saved audio asset")
    ue.log(f"Revolutionary audio imported {len(objects)} assets under {DEST}")


if __name__ == '__main__':
    batch = plan()
    if '--check' in sys.argv:
        print(f"PASS {len(batch)} SoundWaves, {sum(bool(x[2]) for x in batch)} cue jobs, dry run")
    else:
        import unreal
        import_bank(unreal, batch)
