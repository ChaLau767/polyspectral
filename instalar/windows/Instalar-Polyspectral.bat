@echo off
setlocal
rem Instala Polyspectral en Windows: plugin VST3 y CLAP para todos los usuarios,
rem y la aplicacion independiente en la carpeta de programas del usuario.

rem Copiar a "Archivos de programa" necesita permisos de administrador.
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Pidiendo permisos de administrador...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

cd /d "%~dp0"

if not exist "Polyspectral.vst3" (
    echo No encuentro Polyspectral.vst3 junto a este instalador.
    echo Descomprimi el paquete completo antes de ejecutarlo.
    pause
    exit /b 1
)

echo.
echo Instalando Polyspectral...

if exist "%CommonProgramFiles%\VST3\Polyspectral.vst3" rmdir /s /q "%CommonProgramFiles%\VST3\Polyspectral.vst3"
xcopy /E /I /Y /Q "Polyspectral.vst3" "%CommonProgramFiles%\VST3\Polyspectral.vst3" >nul
echo   OK  VST3  -^> %CommonProgramFiles%\VST3

if not exist "%CommonProgramFiles%\CLAP" mkdir "%CommonProgramFiles%\CLAP"
copy /Y "Polyspectral.clap" "%CommonProgramFiles%\CLAP\" >nul
echo   OK  CLAP  -^> %CommonProgramFiles%\CLAP

if not exist "%LOCALAPPDATA%\Programs\Polyspectral" mkdir "%LOCALAPPDATA%\Programs\Polyspectral"
copy /Y "Polyspectral.exe" "%LOCALAPPDATA%\Programs\Polyspectral\" >nul
powershell -NoProfile -Command "$s=(New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('Programs') + '\Polyspectral.lnk'); $s.TargetPath='%LOCALAPPDATA%\Programs\Polyspectral\Polyspectral.exe'; $s.Save()"
echo   OK  Aplicacion independiente (en el menu Inicio como "Polyspectral")

echo.
echo Listo. En Reaper: Options - Preferences - Plug-ins - VST - "Re-scan".
echo.
pause
