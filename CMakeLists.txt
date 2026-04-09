cmake_minimum_required(VERSION 3.16)
project(ThoughtForge VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

set(CMAKE_PREFIX_PATH "D:/Software/msys2/ucrt64")

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets)
find_package(tinyxml2 CONFIG REQUIRED)

set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/VaultEngine.cpp
    src/SidebarExplorer.cpp
    src/WorkspaceArea.cpp
    src/WikiLinkCompleter.cpp
    include/MainWindow.h
    include/VaultEngine.h
    include/SidebarExplorer.h
    include/WorkspaceArea.h
    include/WikiLinkCompleter.h
    r.rc
)

add_executable(ThoughtForge WIN32 ${SOURCES})

target_include_directories(ThoughtForge PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(ThoughtForge PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

set(MICROTEX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/microtex")
set(MICROTEX_RES_DIR "${MICROTEX_DIR}/res")

add_definitions(-DBUILD_QT)
add_definitions(-DHAVE_LOG=0)
add_definitions(-DGRAPHICS_DEBUG=0)

set(MICROTEX_SOURCES
    ${MICROTEX_DIR}/src/atom/atom_basic.cpp
    ${MICROTEX_DIR}/src/atom/atom_char.cpp
    ${MICROTEX_DIR}/src/atom/atom_impl.cpp
    ${MICROTEX_DIR}/src/atom/atom_matrix.cpp
    ${MICROTEX_DIR}/src/atom/atom_row.cpp
    ${MICROTEX_DIR}/src/atom/atom_space.cpp
    ${MICROTEX_DIR}/src/atom/colors_def.cpp
    ${MICROTEX_DIR}/src/atom/unit_conversion.cpp
    ${MICROTEX_DIR}/src/box/box.cpp
    ${MICROTEX_DIR}/src/box/box_factory.cpp
    ${MICROTEX_DIR}/src/box/box_group.cpp
    ${MICROTEX_DIR}/src/box/box_single.cpp
    ${MICROTEX_DIR}/src/core/core.cpp
    ${MICROTEX_DIR}/src/core/formula.cpp
    ${MICROTEX_DIR}/src/core/formula_def.cpp
    ${MICROTEX_DIR}/src/core/glue.cpp
    ${MICROTEX_DIR}/src/core/localized_num.cpp
    ${MICROTEX_DIR}/src/core/macro.cpp
    ${MICROTEX_DIR}/src/core/macro_def.cpp
    ${MICROTEX_DIR}/src/core/macro_impl.cpp
    ${MICROTEX_DIR}/src/core/parser.cpp
    ${MICROTEX_DIR}/src/fonts/alphabet.cpp
    ${MICROTEX_DIR}/src/fonts/font_basic.cpp
    ${MICROTEX_DIR}/src/fonts/font_info.cpp
    ${MICROTEX_DIR}/src/fonts/fonts.cpp
    ${MICROTEX_DIR}/src/utils/string_utils.cpp
    ${MICROTEX_DIR}/src/utils/utf.cpp
    ${MICROTEX_DIR}/src/utils/utils.cpp
    ${MICROTEX_DIR}/src/res/builtin/formula_mappings.res.cpp
    ${MICROTEX_DIR}/src/res/builtin/symbol_mapping.res.cpp
    ${MICROTEX_DIR}/src/res/builtin/tex_param.res.cpp
    ${MICROTEX_DIR}/src/res/builtin/tex_symbols.res.cpp
    ${MICROTEX_DIR}/src/res/font/bi10.def.cpp
    ${MICROTEX_DIR}/src/res/font/bx10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmbsy10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmbx10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmbxti10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmex10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmmi10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmmi10_unchanged.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmmib10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmmib10_unchanged.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmr10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmss10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmssbx10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmssi10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmsy10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmti10.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmti10_unchanged.def.cpp
    ${MICROTEX_DIR}/src/res/font/cmtt10.def.cpp
    ${MICROTEX_DIR}/src/res/font/dsrom10.def.cpp
    ${MICROTEX_DIR}/src/res/font/eufb10.def.cpp
    ${MICROTEX_DIR}/src/res/font/eufm10.def.cpp
    ${MICROTEX_DIR}/src/res/font/i10.def.cpp
    ${MICROTEX_DIR}/src/res/font/moustache.def.cpp
    ${MICROTEX_DIR}/src/res/font/msam10.def.cpp
    ${MICROTEX_DIR}/src/res/font/msbm10.def.cpp
    ${MICROTEX_DIR}/src/res/font/r10.def.cpp
    ${MICROTEX_DIR}/src/res/font/r10_unchanged.def.cpp
    ${MICROTEX_DIR}/src/res/font/rsfs10.def.cpp
    ${MICROTEX_DIR}/src/res/font/sb10.def.cpp
    ${MICROTEX_DIR}/src/res/font/sbi10.def.cpp
    ${MICROTEX_DIR}/src/res/font/si10.def.cpp
    ${MICROTEX_DIR}/src/res/font/special.def.cpp
    ${MICROTEX_DIR}/src/res/font/ss10.def.cpp
    ${MICROTEX_DIR}/src/res/font/stmary10.def.cpp
    ${MICROTEX_DIR}/src/res/font/tt10.def.cpp
    ${MICROTEX_DIR}/src/res/parser/font_parser.cpp
    ${MICROTEX_DIR}/src/res/parser/formula_parser.cpp
    ${MICROTEX_DIR}/src/res/reg/builtin_font_reg.cpp
    ${MICROTEX_DIR}/src/res/reg/builtin_syms_reg.cpp
    ${MICROTEX_DIR}/src/res/sym/amsfonts.def.cpp
    ${MICROTEX_DIR}/src/res/sym/amssymb.def.cpp
    ${MICROTEX_DIR}/src/res/sym/base.def.cpp
    ${MICROTEX_DIR}/src/res/sym/stmaryrd.def.cpp
    ${MICROTEX_DIR}/src/res/sym/symspecial.def.cpp
    ${MICROTEX_DIR}/src/latex.cpp
    ${MICROTEX_DIR}/src/render.cpp
    ${MICROTEX_DIR}/src/platform/qt/graphic_qt.cpp
)

add_library(microtex STATIC ${MICROTEX_SOURCES})

target_include_directories(microtex PUBLIC
    ${MICROTEX_DIR}/src
)

target_link_libraries(microtex PUBLIC
    Qt6::Gui
    Qt6::Widgets
    tinyxml2::tinyxml2
)

target_link_libraries(ThoughtForge PRIVATE microtex)

add_custom_command(TARGET ThoughtForge POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/thoughtforge.ico
        $<TARGET_FILE_DIR:ThoughtForge>/
)
