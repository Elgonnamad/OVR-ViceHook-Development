@echo off
setlocal
cd /d "%~dp0"

rem Set KEROSENE_SOURCE to the local Kerosene source checkout.
if "%KEROSENE_SOURCE%"=="" (
    echo Set KEROSENE_SOURCE to the folder containing include\kerosene_addon.h
    echo Example: set KEROSENE_SOURCE=C:\src\Kerosene
    exit /b 1
)

set "VICEHOOK_SDK=%KEROSENE_SOURCE%\sdk\vicehook"
if not exist "%KEROSENE_SOURCE%\include\kerosene_addon.h" (
    echo Missing "%KEROSENE_SOURCE%\include\kerosene_addon.h"
    exit /b 1
)
if not exist "%VICEHOOK_SDK%\inc\natives.h" (
    echo Missing "%VICEHOOK_SDK%\inc\natives.h"
    exit /b 1
)

where cl >nul 2>&1
if errorlevel 1 (
    echo Run this from an x64 Native Tools Command Prompt for Visual Studio 2022 or newer.
    exit /b 1
)

set "VHLIBDIR="
if exist "%VICEHOOK_SDK%\ViceHook.lib" set "VHLIBDIR=%VICEHOOK_SDK%"
if exist "%VICEHOOK_SDK%\lib\ViceHook.lib" set "VHLIBDIR=%VICEHOOK_SDK%\lib"

if not defined VHLIBDIR (
    where lib >nul 2>&1
    if errorlevel 1 (
        echo Visual Studio lib.exe was not found.
        exit /b 1
    )
    lib /nologo /machine:x64 /def:"%VICEHOOK_SDK%\ViceHook.def" /out:ViceHook.lib
    if errorlevel 1 exit /b 1
    set "VHLIBDIR=%CD%"
)

cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /D_CRT_SECURE_NO_WARNINGS /I"%KEROSENE_SOURCE%\include" /I"%VICEHOOK_SDK%\inc" src\ovr_addon.cpp /Fe:OVR.asi /link /NOLOGO /LIBPATH:"%VHLIBDIR%" ViceHook.lib user32.lib
if errorlevel 1 exit /b 1

if exist ovr_addon.obj del ovr_addon.obj
if exist OVR.exp del OVR.exp
if exist OVR.lib del OVR.lib
if "%VHLIBDIR%"=="%CD%" if exist ViceHook.lib del ViceHook.lib

echo Built OVR.asi
