cmake_minimum_required(VERSION 3.21)
project(perifericos VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui)

# Interfaz común de mis apps (repo comun-qt, traído con git subtree a comun/)
set(COMUN_UI ON)
add_subdirectory(comun)

# El núcleo no usa Widgets: los protocolos del mouse y del teclado, los respaldos y los dispositivos simulados
add_library(pfnucleo STATIC
    nucleo/canalhid.h nucleo/canalhid.cpp
    nucleo/teclas.h nucleo/teclas.cpp
    nucleo/acciones.h nucleo/acciones.cpp
    nucleo/macros.h nucleo/macros.cpp
    nucleo/mouse_m908.h nucleo/mouse_m908.cpp
    nucleo/mouse_compx.h nucleo/mouse_compx.cpp
    nucleo/teclado_evision.h nucleo/teclado_evision.cpp
    nucleo/auriculares.h nucleo/auriculares.cpp
    nucleo/simulado.h nucleo/simulado.cpp
    nucleo/respaldo.h nucleo/respaldo.cpp
)
target_include_directories(pfnucleo PUBLIC nucleo)
target_link_libraries(pfnucleo PUBLIC Qt6::Core Qt6::Gui)
target_compile_definitions(pfnucleo PUBLIC PERIFERICOS_VERSION="${PROJECT_VERSION}")
target_compile_options(pfnucleo PRIVATE -Wall -Wextra)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/escritorio/CMakeLists.txt)
    add_subdirectory(escritorio)
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
