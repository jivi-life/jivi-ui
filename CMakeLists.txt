cmake_minimum_required(VERSION 3.16)
project(lvgl_hello_world LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LVGL_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lvgl")
set(LVGL_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h")
set(LVGL_STATIC_LIB "${LVGL_SOURCE_DIR}/build/lib/liblvgl.a")

set(JIVI_PREFIX "/opt/jivi" CACHE PATH
    "Prefix for Jivi-installed dependencies")
set(JIVI_INCLUDE_DIR "${JIVI_PREFIX}/include")
set(JIVI_LIB_DIR "${JIVI_PREFIX}/lib")

set(SOURCES
  src/main.cpp
  src/util/font_loader.cpp
  src/util/dbus_jivi_api.cpp
  src/component/nav_bar.cpp
  src/component/home_screen.cpp
  src/component/light_widget.cpp
)

set(JIVI_REQUIRED_LIBS
  "${JIVI_LIB_DIR}/libsdbus-c++.so"
  "${JIVI_LIB_DIR}/libjivi_core_client_devicemanager.so"
  "${JIVI_LIB_DIR}/libjivi_core_client_automationservice.so"
)

option(JIVI_DBUS_USE_SSH_DEFAULT
       "Use SSH for D-Bus command execution by default" OFF)
set(JIVI_DBUS_SSH_TARGET_DEFAULT "" CACHE STRING
    "Default SSH target for remote D-Bus (e.g. user@host)")

foreach(path IN ITEMS "${LVGL_CONF_PATH}" "${LVGL_STATIC_LIB}" ${JIVI_REQUIRED_LIBS})
  if(NOT EXISTS "${path}")
    message(FATAL_ERROR "Required file not found: ${path}")
  endif()
endforeach()

find_package(SDL2 REQUIRED)

add_library(lvgl_prebuilt STATIC IMPORTED GLOBAL)
set_target_properties(lvgl_prebuilt PROPERTIES
  IMPORTED_LOCATION "${LVGL_STATIC_LIB}"
  INTERFACE_COMPILE_DEFINITIONS
    "LV_KCONFIG_IGNORE;LV_CONF_PATH=\"${LVGL_CONF_PATH}\";LV_LVGL_H_INCLUDE_SIMPLE"
  INTERFACE_INCLUDE_DIRECTORIES
    "${LVGL_SOURCE_DIR};${CMAKE_CURRENT_SOURCE_DIR}"
)

add_executable(${PROJECT_NAME} ${SOURCES})

set_target_properties(${PROJECT_NAME} PROPERTIES
  BUILD_RPATH "${JIVI_LIB_DIR}"
  INSTALL_RPATH "${JIVI_LIB_DIR}"
)

target_include_directories(${PROJECT_NAME} PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${JIVI_INCLUDE_DIR}"
  "${JIVI_INCLUDE_DIR}/jivi_core/common"
  "${JIVI_INCLUDE_DIR}/sdbus-c++"
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
  JIVI_DBUS_USE_SSH_DEFAULT=$<IF:$<BOOL:${JIVI_DBUS_USE_SSH_DEFAULT}>,1,0>
)

if(JIVI_DBUS_SSH_TARGET_DEFAULT)
  string(REPLACE "\\" "\\\\" JIVI_DBUS_SSH_TARGET_ESCAPED
         "${JIVI_DBUS_SSH_TARGET_DEFAULT}")
  string(REPLACE "\"" "\\\"" JIVI_DBUS_SSH_TARGET_ESCAPED
         "${JIVI_DBUS_SSH_TARGET_ESCAPED}")
  target_compile_definitions(${PROJECT_NAME} PRIVATE
    JIVI_DBUS_SSH_TARGET_DEFAULT="${JIVI_DBUS_SSH_TARGET_ESCAPED}"
  )
endif()

target_link_options(${PROJECT_NAME} PRIVATE "LINKER:--no-as-needed")

target_link_libraries(${PROJECT_NAME} PRIVATE
  lvgl_prebuilt
  SDL2::SDL2
  "${JIVI_LIB_DIR}/libjivi_core_client_devicemanager.so"
  "${JIVI_LIB_DIR}/libjivi_core_client_automationservice.so"
  "${JIVI_LIB_DIR}/libsdbus-c++.so"
  m
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${CMAKE_CURRENT_SOURCE_DIR}/resource"
          "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resource"
  COMMENT "Copying resource directory next to ${PROJECT_NAME}"
)
