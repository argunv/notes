@echo off
REM Скрипт для сборки приложения "Заметки" на Windows

setlocal enabledelayedexpansion

echo === Сборка приложения 'Заметки' ===

REM Проверка наличия CMake
where cmake >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo Ошибка: CMake не установлен!
    echo Скачайте и установите CMake с https://cmake.org/download/
    exit /b 1
)

echo CMake найден

REM Проверка наличия Qt (проверяем через qmake)
where qmake >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo Предупреждение: qmake не найден в PATH
    echo Убедитесь, что Qt установлен и добавлен в PATH
    echo Например: set PATH=%%PATH%%;C:\Qt\5.15.2\msvc2019_64\bin
)

REM Создание директории для сборки
set BUILD_DIR=build
if exist "%BUILD_DIR%" (
    echo Очистка предыдущей сборки...
    rmdir /s /q "%BUILD_DIR%"
)

mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

echo Конфигурация проекта...

REM Определение генератора
REM Попытка использовать Visual Studio, если доступен
where cl >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo Использование генератора Visual Studio...
    cmake .. -G "Visual Studio 17 2022" -A x64
    if %ERRORLEVEL% NEQ 0 (
        cmake .. -G "Visual Studio 16 2019" -A x64
    )
    if %ERRORLEVEL% NEQ 0 (
        cmake .. -G "Visual Studio 15 2017" -A x64
    )
) else (
    REM Использование MinGW Makefiles
    echo Использование генератора MinGW Makefiles...
    cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
)

if %ERRORLEVEL% NEQ 0 (
    echo Ошибка конфигурации CMake!
    cd ..
    exit /b 1
)

echo Сборка проекта...

REM Сборка
where cl >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    REM Visual Studio
    cmake --build . --config Release
) else (
    REM MinGW
    cmake --build . --config Release -j%NUMBER_OF_PROCESSORS%
)

if %ERRORLEVEL% NEQ 0 (
    echo Ошибка сборки!
    cd ..
    exit /b 1
)

echo === Сборка завершена успешно! ===
echo.

cd ..

REM Информация о результатах
echo === Информация о сборке ===
echo.

set EXEC_PATH=build\bin\NotesApp.exe
set FOUND=0

if exist "%EXEC_PATH%" (
    echo [OK] Исполняемый файл: %EXEC_PATH%
    echo.
    echo Запуск приложения:
    echo   %EXEC_PATH%
    set FOUND=1
) else (
    REM Проверяем альтернативные пути для Visual Studio
    set EXEC_PATH=build\Release\NotesApp.exe
    if exist "%EXEC_PATH%" (
        echo [OK] Исполняемый файл: %EXEC_PATH%
        echo.
        echo Запуск приложения:
        echo   %EXEC_PATH%
        set FOUND=1
    ) else (
        set EXEC_PATH=build\Debug\NotesApp.exe
        if exist "%EXEC_PATH%" (
            echo [OK] Исполняемый файл: %EXEC_PATH%
            echo.
            echo Запуск приложения:
            echo   %EXEC_PATH%
            set FOUND=1
        )
    )
)

if %FOUND% EQU 0 (
    echo [ОШИБКА] Исполняемый файл не найден!
    echo Проверьте вывод сборки выше на наличие ошибок.
    echo Возможные пути:
    echo   build\bin\NotesApp.exe
    echo   build\Release\NotesApp.exe
    echo   build\Debug\NotesApp.exe
)

echo.
echo Примечание: Данные приложения сохраняются в %%USERPROFILE%%\.notes_data.json
echo.

endlocal
