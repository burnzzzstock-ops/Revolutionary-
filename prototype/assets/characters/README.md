# Alder Brook character assets

The original Blender character kit for Revolutionary includes AlderBrook_Militia.blend and two portable GLB exports. This Godot adaptation retains their mesh buffers, UVs, 22-bone skins and in-place actions. The two original PNGs were identical in both embedded copies. Each GLB now uses a placeholder material and omits its two embedded PNG buffer views. The remaining views were repacked on four-byte boundaries and accessor indices remapped. The PNGs are stored once, unchanged. The actor module supplies the atlas and palette at runtime. Import these files with the included Godot 4.7.2 settings before running the scene or standalone tests.

The British, officer, militia and worker appearances are fictional variations on two outfits and one adult character. No regimental accuracy or historical likeness is implied. The Blender source was procedurally authored by the project's character lane. The actor has a ground pivot, local -Z forward and no physics body. Its parent owns collision, position and the simulation clock. Civilian carry and work use joint offsets over the original clips. The module uses only the idle and walk actions. Higher speeds reuse a capped walk cycle.

## Original SHA-256

- SK_RV_Militiaman.glb   7606c37550e06b66ab8b90855a3fbc7b3bb396cca3c259e6a1778ed2f3bf1cab
- SK_RV_Officer.glb   f1f7b5045b65957208e62decd91acf6ad7ff8903ca54e36a93d44a7e49afdacd
- T_RV_Militia_BC.png   b11ae56267c02f5b6d2a1f0c14016d8c6bbc90a819f86e1fb37c17c378cc3bbc
- T_RV_Militia_ORM.png   5f7fba7a661064a57b7cbde1396722440b06cbf3722d348ac1ba27f5495bd3aa
