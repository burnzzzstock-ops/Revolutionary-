# Alder Brook village art for Revolutionary 0.3

The Revolutionary Blender art team created the original meshes, UV trim sheet and procedural materials in Blender 4.5.17 LTS. The source library is AlderBrook_Library.blend and the generation scripts ship with the separate Alder Brook source kit. The reference build uses the eleven visual meshes recorded in source_hashes.json. Each hash identifies the exact FBX or texture used for this release. No third-party mesh or photo data is included in these surfaces.

## Import workflow

Use an original Alder Brook kit with manifest.json, FBX and Textures directories. From the repository root, point $blender and $godot at Blender 4.5.17 and the Godot 4.7.2 console executable. Set $kit to the kit directory.

~~~powershell
& $blender -b --factory-startup -t 4 --python-exit-code 11 --python prototype/assets/convert_alderbrook.py -- $kit
& $godot --headless --path prototype --import
Get-ChildItem prototype/assets/generated/*.png.import | ForEach-Object {
    $settings = Get-Content $_.FullName -Raw
    $settings.Replace("mipmaps/generate=false","mipmaps/generate=true").Replace("process/size_limit=0","process/size_limit=2048").Replace("detect_3d/compress_to=1","detect_3d/compress_to=0") | Set-Content -Encoding UTF8 $_.FullName
}
& $godot --headless --path prototype --import
./tools/test.ps1 -Godot $godot
& $godot --headless --path prototype --script res://tests/test_scene.gd -- --procedural-village
~~~

The converter checks SHA-256 and triangle counts against the kit manifest, removes separate Unreal collision meshes and exports a visual GLB in metres with Godot Y up and +Z front. The texture files are copied unchanged. Godot builds 2048 px mipmapped textures from the 4096 px originals. One ORMMaterial3D binds base color, OpenGL normals, and packed red occlusion, green roughness, blue metallic. Scene tests verify dimensions, pivots and wagon cargo state. The game loads procedural substitutes when an optional generated art directory is absent.

Buildings and props use the art kit. Trees, crops, terrain, people, and other unconverted objects remain procedural. Visuals do not add physics, road finding, collision or a horse and driver. The supply wagon follows the existing route and changes its visible load when actual cargo changes. The timed village, house, farm, smithy and wagon capture modes use the running game with its HUD hidden and a closer camera.
