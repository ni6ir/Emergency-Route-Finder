@echo off
if not exist EmergencyRouteFinder.exe (
    echo Program has not been built yet. Run build.bat first.
    pause
    exit /b 1
)
EmergencyRouteFinder.exe
pause
