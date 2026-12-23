@echo off
setlocal
cd /d "%~dp0"

echo [1/3] Cleaning xmake build cache...
call xmake clean
if errorlevel 1 goto :error

echo [2/3] Generating localization keys...
call xmake locgen
if errorlevel 1 goto :error

echo [3/3] Generating CMakeLists.txt...
call xmake project -y -k cmake -m "debug,release,dist,performance" .
if errorlevel 1 goto :error

echo.
echo Setup completed successfully.
exit /b 0

:error
echo.
echo Setup failed with error code %errorlevel%.
pause
exit /b %errorlevel%
