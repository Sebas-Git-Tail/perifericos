find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Todo menos main(): las pruebas usan el mismo código que el programa
add_library(pfescritorio STATIC
    servicios.h servicios.cpp
    piezas.h piezas.cpp
    selectortecla.h selectortecla.cpp
    dialogoaccion.h dialogoaccion.cpp
    dialogoaccioncompx.h dialogoaccioncompx.cpp
    editormacros.h editormacros.cpp
    paginadispositivo.h paginadispositivo.cpp
    paginamouse.h paginamouse.cpp
    paginamousecompx.h paginamousecompx.cpp
    tecladodibujado.h tecladodibujado.cpp
    paginateclado.h paginateclado.cpp
    audio.h audio.cpp
    paginaauriculares.h paginaauriculares.cpp
    ventanaprincipal.h ventanaprincipal.cpp
    iconos/perifericos.qrc
)
set_target_properties(pfescritorio PROPERTIES AUTORCC ON)
target_include_directories(pfescritorio PUBLIC .)
target_link_libraries(pfescritorio PUBLIC pfnucleo comun_ui Qt6::Widgets)
target_compile_options(pfescritorio PRIVATE -Wall -Wextra)

add_executable(perifericos main.cpp)
target_link_libraries(perifericos PRIVATE pfescritorio)
target_compile_options(perifericos PRIVATE -Wall -Wextra)

install(TARGETS perifericos RUNTIME DESTINATION bin)
install(FILES ${PROJECT_SOURCE_DIR}/data/perifericos.desktop DESTINATION share/applications)
install(FILES ${PROJECT_SOURCE_DIR}/data/perifericos.svg DESTINATION share/icons/hicolor/scalable/apps)
install(FILES ${PROJECT_SOURCE_DIR}/data/71-perifericos.rules DESTINATION lib/udev/rules.d)
