@echo off
echo Building Emergency Route Finder...
g++ -std=c++17 -Wall -Wextra -pedantic EmergencyRouteFinder.cpp -o EmergencyRouteFinder.exe
if errorlevel 1 (
    echo.
    echo Build failed. Check the compiler output above.
    pause
    exit /b 1
)
echo.
echo Build successful: EmergencyRouteFinder.exe
pause
