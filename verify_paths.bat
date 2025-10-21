@echo off
echo Verifying Filament paths...
echo.

echo Checking Engine.h:
if exist "E:\filament-v1.12.0\filament-v1.12.0\filament\include\filament\Engine.h" (
    echo [OK] Engine.h found
) else (
    echo [ERROR] Engine.h NOT found
)

echo.
echo Checking Entity.h:
if exist "E:\filament-v1.12.0\filament-v1.12.0\libs\utils\include\utils\Entity.h" (
    echo [OK] Entity.h found
) else (
    echo [ERROR] Entity.h NOT found
)

echo.
echo Checking Release libraries:
if exist "E:\filament-v1.12.0\filament-v1.12.0\Soar\filament\Release\filament.lib" (
    echo [OK] filament.lib found
) else (
    echo [ERROR] filament.lib NOT found in Release
)

echo.
echo Checking Debug libraries:
if exist "E:\filament-v1.12.0\filament-v1.12.0\Soar\filament\Debug\filament.lib" (
    echo [OK] filament.lib found
) else (
    echo [ERROR] filament.lib NOT found in Debug
)

echo.
echo Checking gltfio Release:
if exist "E:\filament-v1.12.0\filament-v1.12.0\Soar\libs\gltfio\Release\gltfio.lib" (
    echo [OK] gltfio.lib found
) else (
    echo [ERROR] gltfio.lib NOT found in Release
)

echo.
pause
