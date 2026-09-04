@echo off
setlocal

set PYTHON_EXE=python
if not "%~1"=="" set PYTHON_EXE=%~1

pushd "%~dp0"
powershell -ExecutionPolicy Bypass -File "%~dp0launch_windows_gui.ps1" -PythonExe "%PYTHON_EXE%" -GuiBackend auto

popd

endlocal
