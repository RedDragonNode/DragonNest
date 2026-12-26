cmake_minimum_required(VERSION 3.28...3.30)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/bootstrap.cmake" NO_POLICY_SCOPE)

project(${_name} VERSION ${_version})

option(ENABLE_FRONTEND_API "Use obs-frontend-api for UI functionality" ON)
option(ENABLE_QT "Use Qt functionality" ON)

include(compilerconfig)
include(defaults)
include(helpers)

add_library(${CMAKE_PROJECT_NAME} MODULE)

find_package(libobs REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::libobs)

find_package(obs-frontend-api REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::obs-frontend-api)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets)
set_target_properties(
  ${CMAKE_PROJECT_NAME}
  PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON
)

# libcurl ships with OBS (bin/64bit/libcurl.dll); used for read-only HTTPS GETs
find_package(CURL REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE CURL::libcurl)

if(WIN32)
  # Reads the version resource of installed plugin DLLs
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE version)
endif()

target_sources(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    src/plugin-main.cpp
    src/http-cache.cpp
    src/http-cache.hpp
    src/catalog.cpp
    src/catalog.hpp
    src/installed.cpp
    src/installed.hpp
    src/version.cpp
    src/version.hpp
    src/plugin-art.cpp
    src/plugin-art.hpp
    src/markdown-view.cpp
    src/markdown-view.hpp
    src/nest-dialog.cpp
    src/nest-dialog.hpp
    src/obs-restart.cpp
    src/obs-restart.hpp
    src/settings.cpp
    src/settings.hpp
    src/zip-install.cpp
    src/zip-install.hpp
)

set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${_name})
