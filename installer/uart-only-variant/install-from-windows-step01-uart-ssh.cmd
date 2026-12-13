@echo off
setlocal
cd /d "%~dp0..\computer"
if not exist "uart_step01.py" goto missing
py -3 -c "import sys; assert sys.version_info >= (3,10)" >nul 2>&1
if not errorlevel 1 goto launcher
python -c "import sys; assert sys.version_info >= (3,10)" >nul 2>&1
if not errorlevel 1 goto python
echo Python 3.10+ is required.
exit /b 1
:launcher
set "ZIGMA_PY=py -3"
goto prepare
:python
set "ZIGMA_PY=python"
:prepare
if not exist ".wizard-venv\Scripts\python.exe" %ZIGMA_PY% -m venv .wizard-venv
if errorlevel 1 exit /b 1
".wizard-venv\Scripts\python.exe" -c "import paramiko, cryptography, serial" >nul 2>&1
if errorlevel 1 ".wizard-venv\Scripts\python.exe" -m pip install -r requirements-wizard.txt
if errorlevel 1 exit /b 1
".wizard-venv\Scripts\python.exe" -u uart_step01.py %*
exit /b %errorlevel%
:missing
echo Missing uart_step01.py. Extract the complete archive first.
exit /b 1
