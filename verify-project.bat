@echo off
REM STM32 Adaptive Cooler - Project Verification
REM Quick check of all necessary files and configuration

setlocal enabledelayedexpansion

echo.
echo =====================================================
echo  STM32 Project Completion Check
echo =====================================================
echo.

set "projectPath=f:\Proj-STM32\STM32_Adaptive_Cooler"
set "passCount=0"
set "totalCount=0"

REM Check driver header files
echo.
echo === Driver Header Files ===
call :checkFile "%projectPath%\Core\Inc\aht20.h" "aht20.h"
call :checkFile "%projectPath%\Core\Inc\bmp280.h" "bmp280.h"
call :checkFile "%projectPath%\Core\Inc\fan_ctrl.h" "fan_ctrl.h"

REM Check driver implementation files
echo.
echo === Driver Implementation Files ===
call :checkFile "%projectPath%\Core\Src\aht20.c" "aht20.c"
call :checkFile "%projectPath%\Core\Src\bmp280.c" "bmp280.c"
call :checkFile "%projectPath%\Core\Src\fan_ctrl.c" "fan_ctrl.c"

REM Check main.c
echo.
echo === Main Program ===
call :checkFile "%projectPath%\Core\Src\main.c" "main.c (integrated)"

REM Check documentation files
echo.
echo === Documentation Files ===
call :checkFile "%projectPath%\QUICK_START.md" "QUICK_START.md"
call :checkFile "%projectPath%\SENSOR_DRIVER_README.md" "SENSOR_DRIVER_README.md"
call :checkFile "%projectPath%\FAN_DRIVER_README.md" "FAN_DRIVER_README.md"
call :checkFile "%projectPath%\FAN_QUICK_REFERENCE.md" "FAN_QUICK_REFERENCE.md"
call :checkFile "%projectPath%\INTEGRATION_GUIDE.md" "INTEGRATION_GUIDE.md"
call :checkFile "%projectPath%\PROJECT_COMPLETION.md" "PROJECT_COMPLETION.md"

REM Summary
echo.
echo === Summary ===
echo PASS COUNT: %passCount% / %totalCount%
echo.

if %passCount% equ %totalCount% (
    echo [SUCCESS] All files are in place!
    echo           Project is ready for compilation.
) else (
    echo [WARNING] Some files are missing!
    echo           Please check the above results.
)

echo.
echo === Next Steps ===
echo 1. Update CMakeLists.txt to include:
echo    - Core/Src/aht20.c
echo    - Core/Src/bmp280.c
echo    - Core/Src/fan_ctrl.c
echo.
echo 2. Run compilation:
echo    cmake --preset debug
echo    cmake --build build/Debug
echo.
echo 3. Flash to STM32F407:
echo    st-flash write build/Debug/STM32_Adaptive_Cooler.bin 0x08000000
echo.
echo 4. Open serial monitor at 115200 bps
echo.

pause
goto :eof

:checkFile
if exist "%~1" (
    echo [PASS] %~2
    set /a passCount+=1
) else (
    echo [FAIL] %~2 (NOT FOUND)
)
set /a totalCount+=1
goto :eof
