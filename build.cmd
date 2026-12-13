@echo off
setlocal
pushd "%~dp0"
if not defined VSCMD_VER (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
)
where cl.exe >nul 2>nul || (echo Install Visual Studio 2022 Build Tools with Desktop development with C++. & exit /b 1)
if not defined OUTDIR set "OUTDIR=%CD%\build"
if not exist "%OUTDIR%" mkdir "%OUTDIR%" || exit /b 1
rc /nologo /fo "%OUTDIR%\menu.res" menu.rc || exit /b 1
set "IM=vendor\imgui"
set "CORE=%IM%\imgui.cpp %IM%\imgui_draw.cpp %IM%\imgui_widgets.cpp %IM%\imgui_tables.cpp"
set "BACKENDS=%IM%\backends\imgui_impl_dx11.cpp %IM%\backends\imgui_impl_win32.cpp"
set "FLAGS=/nologo /std:c++17 /utf-8 /O2 /EHsc /W3 /MP /MT /DNDEBUG /DUNICODE /D_UNICODE /DIMGUI_IMPL_WIN32_DISABLE_GAMEPAD /I%IM% /Isrc"
cl %FLAGS% /Fo"%OUTDIR%\\" /Fe"%OUTDIR%\Fatality.exe" src\*.cpp %CORE% %BACKENDS% "%OUTDIR%\menu.res" /link /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF gdi32.lib imm32.lib dwmapi.lib || exit /b 1
echo Built %OUTDIR%\Fatality.exe
if /i "%~1"=="test" (
  pushd "%OUTDIR%"
  cl /nologo /std:c++17 /utf-8 /O2 /EHsc /MT /DNDEBUG /DUNICODE /D_UNICODE /I"%~dp0vendor\imgui" /I"%~dp0src" "%~dp0tests\interaction.cpp" ui.obj pages.obj icons.obj lua.obj mascot.obj skins.obj imgui.obj imgui_draw.obj imgui_tables.obj imgui_widgets.obj menu.res user32.lib /Feinteraction.exe || exit /b 1
  interaction.exe || exit /b 1
  cl /nologo /std:c++17 /utf-8 /O2 /EHsc /MT /DNDEBUG /DUNICODE /D_UNICODE /I"%~dp0vendor\imgui" /I"%~dp0src" "%~dp0tests\catalog.cpp" ui.obj icons.obj imgui.obj imgui_draw.obj imgui_tables.obj imgui_widgets.obj menu.res user32.lib /Fecatalog.exe || exit /b 1
  catalog.exe || exit /b 1
  popd
)
popd
endlocal
