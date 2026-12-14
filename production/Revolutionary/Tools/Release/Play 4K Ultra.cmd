@echo off
setlocal
if not exist "%~dp0Revolutionary.exe" exit /b 2
start "" /D "%~dp0." "%~dp0Revolutionary.exe" -d3d12 -VillageUltra -fullscreen -ResX=3840 -ResY=2160 -ExecCmds="sg.ViewDistanceQuality 4,sg.TextureQuality 4,sg.ShadowQuality 4,sg.AntiAliasingQuality 4,sg.PostProcessQuality 4,sg.EffectsQuality 4,sg.FoliageQuality 4,sg.ShadingQuality 4,r.AntiAliasingMethod 2,r.TemporalAA.Quality 2,r.Shadow.MaxCSMResolution 4096,r.Shadow.RadiusThreshold 0,r.ContactShadows 1,r.MaxAnisotropy 16,r.MotionBlurQuality 0,r.SceneColorFringeQuality 0,r.Tonemapper.Sharpen 0.45,r.DynamicRes.OperationMode 0,r.ScreenPercentage 100"
