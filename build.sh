#!/bin/bash

# Скрипт для кроссплатформенной сборки приложения "Заметки"
# Поддерживает macOS и Linux

set -e  # Остановка при ошибке

# Цвета для вывода
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}=== Сборка приложения 'Заметки' ===${NC}"

# Определение платформы
OS="$(uname -s)"
case "${OS}" in
    Linux*)     PLATFORM="Linux";;
    Darwin*)    PLATFORM="macOS";;
    *)          echo -e "${RED}Неподдерживаемая платформа: ${OS}${NC}"; exit 1;;
esac

echo -e "${YELLOW}Платформа: ${PLATFORM}${NC}"

# Проверка наличия CMake
if ! command -v cmake &> /dev/null; then
    echo -e "${RED}Ошибка: CMake не установлен!${NC}"
    echo "Установите CMake:"
    if [ "${PLATFORM}" = "macOS" ]; then
        echo "  brew install cmake"
    else
        echo "  sudo apt-get install cmake"
    fi
    exit 1
fi

# Проверка версии CMake
CMAKE_VERSION=$(cmake --version | head -n1 | cut -d' ' -f3)
CMAKE_MAJOR=$(echo $CMAKE_VERSION | cut -d'.' -f1)
CMAKE_MINOR=$(echo $CMAKE_VERSION | cut -d'.' -f2)

if [ "$CMAKE_MAJOR" -lt 3 ] || ([ "$CMAKE_MAJOR" -eq 3 ] && [ "$CMAKE_MINOR" -lt 16 ]); then
    echo -e "${RED}Ошибка: Требуется CMake 3.16 или выше (установлено: ${CMAKE_VERSION})${NC}"
    exit 1
fi

echo -e "${GREEN}CMake версия: ${CMAKE_VERSION}${NC}"

# Проверка наличия Qt
if ! command -v qmake &> /dev/null; then
    echo -e "${YELLOW}Предупреждение: qmake не найден в PATH${NC}"
    echo "Убедитесь, что Qt установлен и добавлен в PATH"
    if [ "${PLATFORM}" = "macOS" ]; then
        echo "Для Homebrew Qt:"
        echo "  export PATH=\"/opt/homebrew/opt/qt@5/bin:\$PATH\""
        echo "  или"
        echo "  export PATH=\"/opt/homebrew/opt/qt/bin:\$PATH\""
    fi
fi

# Создание директории для сборки
BUILD_DIR="build"
if [ -d "$BUILD_DIR" ]; then
    echo -e "${YELLOW}Очистка предыдущей сборки...${NC}"
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo -e "${GREEN}Конфигурация проекта...${NC}"

# Конфигурация CMake
if [ "${PLATFORM}" = "macOS" ]; then
    # Для macOS используем генератор по умолчанию (Unix Makefiles)
    cmake .. -DCMAKE_BUILD_TYPE=Release
else
    # Для Linux
    cmake .. -DCMAKE_BUILD_TYPE=Release
fi

if [ $? -ne 0 ]; then
    echo -e "${RED}Ошибка конфигурации CMake!${NC}"
    exit 1
fi

echo -e "${GREEN}Сборка проекта...${NC}"

# Сборка
cmake --build . --config Release -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

if [ $? -ne 0 ]; then
    echo -e "${RED}Ошибка сборки!${NC}"
    exit 1
fi

echo -e "${GREEN}=== Сборка завершена успешно! ===${NC}"

# Информация о результатах
echo ""
echo -e "${YELLOW}=== Информация о сборке ===${NC}"

cd ..

if [ "${PLATFORM}" = "macOS" ]; then
    APP_PATH="build/bin/NotesApp.app"
    if [ -d "$APP_PATH" ]; then
        echo -e "${GREEN}✓ Приложение создано: ${APP_PATH}${NC}"
        echo ""
        echo -e "${YELLOW}Запуск приложения:${NC}"
        echo "  ${GREEN}open ./${APP_PATH}${NC}"
        echo "  или"
        echo "  ${GREEN}./${APP_PATH}/Contents/MacOS/NotesApp${NC}"
    else
        EXEC_PATH="build/bin/NotesApp"
        if [ -f "$EXEC_PATH" ]; then
            echo -e "${GREEN}✓ Исполняемый файл: ${EXEC_PATH}${NC}"
            echo ""
            echo -e "${YELLOW}Запуск приложения:${NC}"
            echo "  ${GREEN}./${EXEC_PATH}${NC}"
        else
            echo -e "${RED}✗ Исполняемый файл не найден${NC}"
            echo "Проверьте вывод сборки выше на наличие ошибок."
        fi
    fi
else
    EXEC_PATH="build/bin/NotesApp"
    if [ -f "$EXEC_PATH" ]; then
        echo -e "${GREEN}✓ Исполняемый файл: ${EXEC_PATH}${NC}"
        echo ""
        echo -e "${YELLOW}Запуск приложения:${NC}"
        echo "  ${GREEN}./${EXEC_PATH}${NC}"
    else
        echo -e "${RED}✗ Исполняемый файл не найден${NC}"
        echo "Проверьте вывод сборки выше на наличие ошибок."
    fi
fi

echo ""
echo -e "${YELLOW}Примечание:${NC} Данные приложения сохраняются в ~/.notes_data.json"
echo ""
