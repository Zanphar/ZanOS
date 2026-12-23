@echo off
setlocal EnableExtensions
rem Package the complete ZanOS source for the web site.
rem Output: site\downloads\ZanOS-1.1-source.tar.gz and its .sha256 file.
rem Run from the project folder: distro.bat
rem It includes the ZanOS project and os-sources\: the source code of the
rem software in the image (Debian source packages and the extra layers).
rem It prints every step and every file it copies, leaves out or removes.

echo ZanOS source packager
set "NAME=ZanOS-1.1-source"
set "HERE=%~dp0"
if "%HERE:~-1%"=="\" set "HERE=%HERE:~0,-1%"
set "OUTDIR=%HERE%\site\downloads"
set "OUT=%OUTDIR%\%NAME%.tar.gz"
set "ZHTML=%HERE%\site\download.html"
echo Project folder: %HERE%
echo Output archive: %OUT%
echo Output hash:    %OUT%.sha256
echo Download page:  %ZHTML%

echo.
echo == 1. Check the project files and tools ==
echo Check: %HERE%\build.sh
if not exist "%HERE%\build.sh" (
  echo Run this from the ZanOS project folder ^(build.sh is missing^).
  exit /b 1
)
echo   found build.sh
set "TAR=%SystemRoot%\System32\tar.exe"
echo Check: %TAR%
if not exist "%TAR%" (
  echo Windows tar.exe was not found. Use Windows 10 or newer.
  exit /b 1
)
echo   found tar.exe
echo Check: PowerShell
where powershell >nul 2>nul
if errorlevel 1 (
  echo PowerShell was not found.
  exit /b 1
)
echo   found PowerShell

echo.
echo == 2. Make the output folder and a temp folder ==
if exist "%OUTDIR%" (
  echo   exists: %OUTDIR%
) else (
  echo   create: %OUTDIR%
)
if not exist "%OUTDIR%" mkdir "%OUTDIR%"
set "STAGE=%TEMP%\zanos-distro-%RANDOM%-%RANDOM%"
set "ROOT=%STAGE%\%NAME%"
echo   temp folder: %STAGE%
echo   source root in the archive: %NAME%\
mkdir "%STAGE%" || goto fail
echo   created: %STAGE%

echo.
echo == 3. Get the software sources for os-sources ==
echo List: %HERE%\tools\os-sources.tsv
echo Folder: %HERE%\os-sources
if not exist "%HERE%\tools\os-sources.tsv" (
  echo tools\os-sources.tsv is missing; the archive would hold no software sources.
  goto fail
)
if not exist "%HERE%\tools\get-os-sources.ps1" (
  echo tools\get-os-sources.ps1 is missing.
  goto fail
)
echo Run: powershell -File "%HERE%\tools\get-os-sources.ps1"
powershell -NoProfile -ExecutionPolicy Bypass -File "%HERE%\tools\get-os-sources.ps1"
if errorlevel 1 (
  echo Could not download the software sources.
  goto fail
)

echo.
echo == 4. Copy the source tree ==
echo Leave out: .freebuff, dist, work, site\downloads (except HOW-TO.txt), shot-*.png, *.pyc, __pycache__
echo Run: robocopy "%HERE%" "%ROOT%" /E /V /XD "%HERE%\.freebuff" "%HERE%\dist" "%HERE%\work" "%HERE%\site\downloads" /XF "shot-*.png" "*.pyc"
robocopy "%HERE%" "%ROOT%" /E /V /XD "%HERE%\.freebuff" "%HERE%\dist" "%HERE%\work" "%HERE%\site\downloads" /XF "shot-*.png" "*.pyc"
if errorlevel 8 (
  echo Could not copy the source files.
  goto fail
)
if not exist "%ROOT%\site\downloads" (
  echo   make: site\downloads\
  mkdir "%ROOT%\site\downloads"
)
if exist "%HERE%\site\downloads\HOW-TO.txt" (
  echo   copy: site\downloads\HOW-TO.txt
  copy /Y "%HERE%\site\downloads\HOW-TO.txt" "%ROOT%\site\downloads\HOW-TO.txt" >nul
) else (
  echo   note: site\downloads\HOW-TO.txt is missing
)

echo.
echo == 5. Remove files that are not part of the source ==
echo Remove tools\*.png (test screenshots):
for %%F in ("%ROOT%\tools\*.png") do @echo   remove: tools\%%~nxF
del /Q "%ROOT%\tools\*.png" 2>nul
echo Remove shot-*.png (temporary screenshots):
for %%F in ("%ROOT%\shot-*.png") do @echo   remove: %%~nxF
del /Q "%ROOT%\shot-*.png" 2>nul
echo Remove __pycache__ folders:
for /d /r "%ROOT%" %%D in (__pycache__) do @if exist "%%D" echo   remove: %%D
for /d /r "%ROOT%" %%D in (__pycache__) do @if exist "%%D" rmdir /S /Q "%%D"
echo Remove *.pyc files:
for /r "%ROOT%" %%F in (*.pyc) do @if exist "%%F" echo   remove: %%F
del /S /Q "%ROOT%\*.pyc" 2>nul
echo Remove *.part files (unfinished downloads):
for /r "%ROOT%" %%F in (*.part) do @if exist "%%F" echo   remove: %%F
del /S /Q "%ROOT%\*.part" 2>nul

echo.
echo == 6. List the source files in the archive ==
powershell -NoProfile -Command "$r=(Resolve-Path -LiteralPath $env:ROOT).Path; $f=Get-ChildItem -LiteralPath $r -Recurse -File -Force | Sort-Object FullName; foreach ($i in $f) { Write-Host ('  ' + $i.FullName.Substring($r.Length + 1)) }; Write-Host ('  total: ' + $f.Count + ' files')"
if errorlevel 1 (
  echo Could not list the source files.
  goto fail
)

echo.
echo == 7. Write the archive ==
echo Run: "%TAR%" -C "%STAGE%" -czf "%OUT%" "%NAME%"
"%TAR%" -C "%STAGE%" -czf "%OUT%" "%NAME%"
if errorlevel 1 (
  echo Could not write %OUT%.
  goto fail
)
for %%F in ("%OUT%") do echo   archive: %OUT% - %%~zF bytes

echo.
echo == 8. Set the file modes in the archive ==
echo Run: powershell -File "%HERE%\tools\archive-modes.ps1" -Archive "%OUT%" -Root "%ROOT%"
powershell -NoProfile -ExecutionPolicy Bypass -File "%HERE%\tools\archive-modes.ps1" -Archive "%OUT%" -Root "%ROOT%"
if errorlevel 1 (
  echo Could not set the file modes in %OUT%.
  goto fail
)
echo   file modes set

echo.
echo == 9. Write the SHA-256 hash file ==
set "ZOUT=%OUT%"
set "ZSUM=%OUT%.sha256"
set "ZNAME=%NAME%.tar.gz"
echo Hash file: %ZSUM%
powershell -NoProfile -Command "$h=(Get-FileHash -Algorithm SHA256 -LiteralPath $env:ZOUT).Hash.ToLower(); [IO.File]::WriteAllText($env:ZSUM, ($h + '  ' + $env:ZNAME + \"`n\"))"
if errorlevel 1 (
  echo Could not write the hash file.
  goto fail
)
set "ZHEX="
for /f "tokens=1" %%H in ('type "%ZSUM%"') do set "ZHEX=%%H"
echo   SHA-256: %ZHEX%
echo   hash file text: %ZHEX%  %ZNAME%

echo.
echo == 10. Update the hash on the download page ==
if not exist "%ZHTML%" goto nohtml
echo   page: %ZHTML%
powershell -NoProfile -Command "$t=[IO.File]::ReadAllText($env:ZHTML); $m=[regex]::Match($t,'(?<=<code id=\"source-hash\">)[0-9a-f]{64}'); if ($m.Success) { Write-Host ('  old hash on the page: ' + $m.Value) } else { Write-Host '  old hash on the page: not found' }; $h=$env:ZHEX; $t=$t -replace '(?<=<code id=\"source-hash\">)[0-9a-f]{64}',$h; $t=$t -replace '(?<=data-copy=\")[0-9a-f]{64}(?=\" id=\"source-hash-copy\")',$h; [IO.File]::WriteAllText($env:ZHTML,$t); $n=[regex]::Match($t,'(?<=<code id=\"source-hash\">)[0-9a-f]{64}'); if ($n.Success) { Write-Host ('  new hash on the page: ' + $n.Value) } else { Write-Host '  new hash on the page: not found' }; if ($n.Value -ne $h) { Write-Host 'The hash on the download page does not match the new archive.'; exit 1 }; Write-Host '  page hash updated'"
if errorlevel 1 (
  echo Could not update %ZHTML%.
  goto fail
)
goto done
:nohtml
echo   no download page at %ZHTML%; nothing to update
:done

echo.
echo == 11. Update CHANGES.md ==
if not exist "%HERE%\tools\update-changes.py" goto nochanges
set "ZPY="
for %%P in (python.exe python3.exe) do if not defined ZPY (for /f "delims=" %%F in ('where %%P 2^>nul') do if not defined ZPY set "ZPY=%%F")
if not defined ZPY goto nochangespy
"%ZPY%" "%HERE%\tools\update-changes.py"
if errorlevel 1 echo Note: could not update CHANGES.md automatically.
goto changesdone
:nochangespy
echo Python not found; skipped the automatic CHANGES.md update.
goto changesdone
:nochanges
echo tools\update-changes.py is missing; skipped the automatic CHANGES.md update.
:changesdone

echo.
echo == Done ==
echo Clean up the temp folder: %STAGE%
rmdir /S /Q "%STAGE%" >nul 2>nul
echo Source package: %OUT%
echo SHA-256: %ZHEX%
echo Hash file: %ZSUM%
echo Done.
exit /b 0

:fail
echo.
echo Clean up the temp folder: %STAGE%
if exist "%STAGE%" rmdir /S /Q "%STAGE%" >nul 2>nul
exit /b 1
