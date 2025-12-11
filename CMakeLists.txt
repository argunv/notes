cmake_minimum_required(VERSION 3.16)

# Настройка для macOS ДО вызова project()
if(APPLE)
    # Автоматическое определение пути к macOS SDK
    execute_process(
        COMMAND xcrun --show-sdk-path
        OUTPUT_VARIABLE MACOS_SDK_PATH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    
    if(MACOS_SDK_PATH)
        set(CMAKE_OSX_SYSROOT "${MACOS_SDK_PATH}" CACHE PATH "Path to macOS SDK")
        message(STATUS "Найден macOS SDK: ${MACOS_SDK_PATH}")
    endif()
    
    # Установка минимальной версии macOS для совместимости
    # Qt 6 требует минимум macOS 10.15 для std::filesystem
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS deployment target")
    endif()
endif()

project(NotesApp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Автоматическое обнаружение и настройка Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Поиск Qt5 или Qt6
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets)

# Настройка для macOS
if(APPLE)
    # Настройка для bundle приложения
    set(MACOSX_BUNDLE_BUNDLE_NAME "Заметки")
    set(MACOSX_BUNDLE_GUI_IDENTIFIER "com.notesapp.notes")
    set(MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}")
    set(MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
    set(MACOSX_BUNDLE_COPYRIGHT "Copyright © 2024")
endif()

# Исходные файлы
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/Note.cpp
    src/NotesManager.cpp
)

set(HEADERS
    src/MainWindow.h
    src/Note.h
    src/NotesManager.h
)

# Создание исполняемого файла
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Подключение Qt библиотек
target_link_libraries(${PROJECT_NAME} 
    PRIVATE 
    Qt${QT_VERSION_MAJOR}::Core 
    Qt${QT_VERSION_MAJOR}::Widgets
)

# Настройка путей к заголовкам для macOS
if(APPLE AND CMAKE_OSX_SYSROOT)
    # Получаем путь к стандартным заголовкам C++
    execute_process(
        COMMAND xcrun --show-sdk-path
        OUTPUT_VARIABLE SDK_PATH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    
    if(SDK_PATH)
        # Добавляем пути к стандартным заголовкам C++
        set(CXX_INCLUDE_PATH "${SDK_PATH}/usr/include/c++/v1")
        if(EXISTS "${CXX_INCLUDE_PATH}")
            target_include_directories(${PROJECT_NAME} PRIVATE "${CXX_INCLUDE_PATH}")
        endif()
        
        # Убеждаемся, что используется правильный sysroot
        target_compile_options(${PROJECT_NAME} PRIVATE
            -isysroot "${SDK_PATH}"
            -stdlib=libc++
        )
        target_link_options(${PROJECT_NAME} PRIVATE
            -isysroot "${SDK_PATH}"
            -stdlib=libc++
        )
    endif()
endif()

# Настройка для macOS bundle
if(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_STRING "Заметки ${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE ""
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    )
endif()

# Настройка для Windows
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# Установка выходного каталога
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# Вывод информации о конфигурации
message(STATUS "=== Конфигурация проекта ===")
message(STATUS "Проект: ${PROJECT_NAME} v${PROJECT_VERSION}")
message(STATUS "Qt версия: ${QT_VERSION_MAJOR}")
message(STATUS "C++ стандарт: ${CMAKE_CXX_STANDARD}")
message(STATUS "Компилятор: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
if(APPLE)
    message(STATUS "macOS SDK: ${CMAKE_OSX_SYSROOT}")
    message(STATUS "Deployment target: ${CMAKE_OSX_DEPLOYMENT_TARGET}")
endif()
message(STATUS "===========================")
