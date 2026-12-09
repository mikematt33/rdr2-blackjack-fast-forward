@echo off
setlocal
pushd "%~dp0"
if not exist build mkdir build
lib /nologo /machine:x64 /def:ScriptHookRDR2.def /out:build\ScriptHookRDR2.lib
if errorlevel 1 goto failure
cl /nologo /std:c++20 /EHsc /MT /O2 /W4 /WX /LD /Fo:build\ /Fe:build\BlackjackFastForward.asi BlackjackFastForward.cpp /link /MACHINE:X64 /INCREMENTAL:NO build\ScriptHookRDR2.lib version.lib user32.lib
if errorlevel 1 goto failure
popd
exit /b 0

:failure
popd
exit /b 1
