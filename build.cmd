@echo off
setlocal
cd /d "%~dp0"
set "ARCH=%VSCMD_ARG_TGT_ARCH%"
if /i not "%ARCH%"=="x64" if /i not "%ARCH%"=="x86" (
    echo Run from the x64 or x86 Native Tools Command Prompt for Visual Studio 2022.
    exit /b 1
)
set "OUT=bin\%ARCH%"
if not exist "%OUT%" mkdir "%OUT%"
if /i "%~1"=="cli" goto cli
if /i "%~1"=="tray" goto tray
if not "%~1"=="" if /i not "%~1"=="core" exit /b 2
cl /nologo /std:c++17 /utf-8 /O1 /MT /W4 /EHsc /LD keyboard.cpp user32.lib /Fo%OUT%\keyboard.obj /Fe%OUT%\CvnssCore.dll /link /INCREMENTAL:NO /OPT:REF /OPT:ICF /IMPLIB:%OUT%\CvnssCore.lib
if errorlevel 1 exit /b 1
if /i "%~1"=="core" exit /b 0
:tray
if not exist "%OUT%\CvnssCore.dll" exit /b 1
"%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe" /nologo /codepage:65001 /target:winexe /platform:%ARCH% /optimize+ /out:%OUT%\CVNSS4.exe /r:System.Windows.Forms.dll /r:System.Drawing.dll /win32icon:on.ico /win32manifest:app.manifest /resource:on.ico,on.ico /resource:off.ico,off.ico /resource:%OUT%\CvnssCore.dll,CvnssCore.dll Tray.cs EmbeddedCore.cs
exit /b %errorlevel%
:cli
rc /nologo /fo %OUT%\app.res app.rc
if errorlevel 1 exit /b 1
cl /nologo /c /std:c++17 /utf-8 /O1 /MD /EHsc keyboard.cpp /Fo%OUT%\keyboard-cli.obj
if errorlevel 1 exit /b 1
cl /nologo /clr /utf-8 /O1 /MD /EHa /Fo%OUT%\TrayCli.obj TrayCli.cpp %OUT%\keyboard-cli.obj %OUT%\app.res user32.lib /Fe%OUT%\CVNSS4-CLI.exe /link /SUBSYSTEM:WINDOWS /ENTRY:main /ASSEMBLYRESOURCE:on.ico,on.ico /ASSEMBLYRESOURCE:off.ico,off.ico /MANIFEST:EMBED /MANIFESTINPUT:app.manifest /MANIFESTUAC:NO /INCREMENTAL:NO /OPT:REF
exit /b %errorlevel%
