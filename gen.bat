@echo off
rem Regenerate samples\<name>\gen for every sample model using gb-device-generator.
rem Usage: gen.bat [--only NAME]... [--generator PATH]
setlocal
set "ROOT=%~dp0"

where py >nul 2>nul
if not errorlevel 1 goto use_py
where python >nul 2>nul
if not errorlevel 1 goto use_python

echo gen.bat: Python 3 is required to run gb-device-generator 1>&2
exit /b 1

:use_py
py -3 "%ROOT%tools\generate_samples.py" %*
exit /b %errorlevel%

:use_python
python "%ROOT%tools\generate_samples.py" %*
exit /b %errorlevel%
