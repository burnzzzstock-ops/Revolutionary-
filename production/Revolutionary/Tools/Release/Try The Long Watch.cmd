@echo off
setlocal
if not exist "%~dp0Revolutionary.exe" exit /b 2
start "" /D "%~dp0." "%~dp0Revolutionary.exe" -LongWatch -UserDir="%~dp0LongWatchTrial" -d3d12 -fullscreen -ResX=2560 -ResY=1440 -ExecCmds="sg.ViewDistanceQuality 4,sg.TextureQuality 4,sg.ShadowQuality 3,sg.AntiAliasingQuality 4,sg.PostProcessQuality 3,sg.EffectsQuality 3,r.AntiAliasingMethod 2,r.MaxAnisotropy 16,r.MotionBlurQuality 0,r.SceneColorFringeQuality 0,r.Tonemapper.Sharpen 0.45,r.DynamicRes.OperationMode 0,r.ScreenPercentage 100"
