# Separate Unreal 5.9 and 5.8 compile copies

Use 5.9 as the primary production candidate. Use 5.8 as an explicit fallback in a separate copy. Successful portable C++ tests and a structural preflight do not establish Unreal compatibility; each engine must compile the editor target before it is accepted.

## Audit

The current `Unreal.ps1` accepts only 5.9 and builds its adjacent project in place. Keep it unchanged for its existing workflow. Use `Unreal-Isolated.ps1` for this two-engine workflow instead.

The source `.uproject` associates with 5.9. Both target files use `BuildSettingsVersion.Latest` and `EngineIncludeOrderVersion.Latest`; neither names a 5.9-specific enum. The new tool preserves those files. Each engine's UBT resolves its own defaults. Those defaults and engine APIs can differ, so a 5.9 success is not a 5.8 compile result. The module lists Core, CoreUObject, Engine, InputCore, UMG, Slate and SlateCore and uses explicit/shared PCHs. There is no target-file change justified before the actual compilers report a problem.

The new preflight reads the selected engine's `Build.version`, verifies that it matches the requested 5.9 or 5.8, and checks Build.bat, UBT and both editor executables. It validates the project inputs and rejects overlapping or linked copy paths. `Ready` means those structural checks passed; it does not mean the download is verified, MSVC/Windows SDK are installed, C++ APIs compile, assets import or an editor session succeeds. Compiler and SDK selection remains with that engine's UBT and is reported in its compile log.

## Commands after the installations finish

Run PowerShell 7 from `production/Revolutionary`. Set `$UE59` and `$UE58` to the completed installation roots containing `Engine`. Set `$Copies` to a new folder outside the working checkout and both installations, on a drive with sufficient build space. No location is inferred from the user's profile or Launcher configuration.

```powershell
$primary = @{ EngineRoot=$UE59; EngineVersion='5.9'; CopiesRoot=$Copies }
./Tools/Unreal-Isolated.ps1 @primary -Action Preflight | Format-List
./Tools/Unreal-Isolated.ps1 @primary -Action Clone
./Tools/Unreal-Isolated.ps1 @primary -Action Build -WhatIf
./Tools/Unreal-Isolated.ps1 @primary -Action Build
```

The primary project is `$Copies/UE-5.9/Revolutionary/Revolutionary.uproject`. If a fallback is needed, use the other engine explicitly:

```powershell
$fallback = @{ EngineRoot=$UE58; EngineVersion='5.8'; CopiesRoot=$Copies }
./Tools/Unreal-Isolated.ps1 @fallback -Action Preflight | Format-List
./Tools/Unreal-Isolated.ps1 @fallback -Action Clone
./Tools/Unreal-Isolated.ps1 @fallback -Action Build -WhatIf
./Tools/Unreal-Isolated.ps1 @fallback -Action Build
```

The fallback is `$Copies/UE-5.8/Revolutionary/Revolutionary.uproject`. Failures do not automatically launch another compile. Inspect the actual log and decide whether the issue is an incomplete install, toolchain setup, or source compatibility before choosing the next engine.

## Copy and build boundaries

`Clone` uses `Copy-Item` for the `.uproject`, source files (`.h`, `.hpp`, `.c`, `.cpp`, `.cc`, `.inl`, `.cs`) and Config `.ini` files. It changes EngineAssociation only in the new descriptor. It copies no Git metadata, Content/uassets, previous saves, binaries, intermediate output, downloaded engine files, art exports, caches or private configuration. Engine-authored binary assets must not be moved backward from 5.9 to 5.8. This is a code/config editor compile probe; each engine's original-asset import and runtime tests are separate later checks.

An existing destination is rejected, never replaced or recursively deleted. For a fresh source revision, choose a fresh `$Copies` folder. The marker in each copy binds it to the selected engine version, engine path and source root. `Build` verifies the marker and copied descriptor before invoking the selected engine's Build.bat with `RevolutionaryEditor Win64 Development -Project=... -WaitMutex -NoHotReloadFromIDE`. It neither launches an editor nor installs a toolchain. Compile logs go to the copy's `Saved/Logs`; process-local cache overrides point to the copy's `Local/EngineCache` and are restored afterward. No persistent environment or system setting is changed by the script.

A successful compile report also requires the nonempty `Binaries/Win64/UnrealEditor-Revolutionary.dll` and records its SHA-256. It is not an editor-run, asset-import, cook or packaged-game result.

`-WhatIf` validates the planned Clone or Build but performs no copy, cache/log creation, environment override or engine command. Preflight always performs read-only checks. No engine command runs during the synthetic tests:

```powershell
./Tools/Test-Unreal-Isolated.ps1
```

These tests build small fake version/source trees under `Saved/ToolTests`, verify both versions and exclusions, protect the original descriptor, reject missing/malformed versions and in-place copies, and check dry-run build behavior. Their placeholder engine executables are never run.
