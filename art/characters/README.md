# Alder Brook characters and draft team

Original Blender 4.5 LTS procedural sources. Run from this directory in a scratch checkout with Blender and Python on your path.

```powershell
blender -b --factory-startup --python-exit-code 1 -P build.py
blender -b --factory-startup --python-exit-code 1 -P verify.py -- ./build
blender -b --factory-startup --python-exit-code 1 -P horse.py -- ./build
python share_atlas.py
```

The build directory receives the editable character library, two skinned GLBs, individual animation and level-of-detail FBX exports, shared textures and the original draft horse. The atlas step writes the two slim GLBs and shared maps to `prototype/assets/characters`. Copy `build/DraftHorse.glb` there when updating the horse. Reimport the prototype before testing. The committed exports allow a fresh checkout to load the same rigs without running Blender.

The horse uses vertex colors for its coat and harness. Its movement follows the saved route phase. The human figures use one adult foundation, two outfits, a shared atlas and palette variations. They are prototypes. Officer, civilian and military variants do not depict individual historical figures. Character collision, greater facial variety and more animations remain open.
