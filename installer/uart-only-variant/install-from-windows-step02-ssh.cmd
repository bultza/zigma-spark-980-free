@echo off
setlocal
cd /d "%~dp0..\computer"
echo [%date% %time%] Zigma Free UART variant Step 02 - preparing Python.
if not exist "pairing_ssh.py" goto not_extracted
py -3 -c "import sys; assert sys.version_info >= (3,10)" >nul 2>&1
if not errorlevel 1 goto use_launcher
python -c "import sys; assert sys.version_info >= (3,10)" >nul 2>&1
if not errorlevel 1 goto use_python
echo Python 3.10+ is required. Install it from https://www.python.org/downloads/windows/
exit /b 1
:use_launcher
set "ZIGMA_PY=py -3"
goto prepare
:use_python
set "ZIGMA_PY=python"
:prepare
if exist ".wizard-venv\Scripts\python.exe" goto dependencies
%ZIGMA_PY% -m venv .wizard-venv
if errorlevel 1 goto failed
:dependencies
".wizard-venv\Scripts\python.exe" -c "import paramiko, cryptography" >nul 2>&1
if not errorlevel 1 goto run
".wizard-venv\Scripts\python.exe" -m pip install -r "requirements-wizard.txt"
if errorlevel 1 goto failed
:run
".wizard-venv\Scripts\python.exe" -u "pairing_ssh.py" %*
if errorlevel 1 goto failed
exit /b 0
:not_extracted
echo Missing pairing_ssh.py. Extract the complete deployment archive first.
exit /b 1
:failed
echo Step 02 stopped. Read the error above. Do not resend pairing blindly.
exit /b 1
