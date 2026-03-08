cmake_minimum_required(VERSION 3.16)
project(lvgl_hello_world C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lvgl/CMakeLists.txt")
  message(FATAL_ERROR
    "LVGL not found at third_party/lvgl.\n"
    "Add it first, for example:\n"
    "  git clone https://github.com/lvgl/lvgl.git third_party/lvgl\n"
  )
endif()

set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h" CACHE FILEPATH "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)

option(JIVI_DBUS_USE_SSH_DEFAULT
       "Use SSH for D-Bus command execution by default" OFF)
set(JIVI_DBUS_SSH_TARGET_DEFAULT "" CACHE STRING
    "Default SSH target for remote D-Bus (e.g. user@host)")
set(JIVI_PREFIX "/opt/jivi" CACHE PATH
    "Prefix for Jivi-installed dependencies (e.g. sdbus-c++)")
set(SDBUS_INCLUDE_DIRS "${JIVI_PREFIX}/include" "${JIVI_PREFIX}/include/sdbus-c++")
set(SDBUS_LIBRARY "${JIVI_PREFIX}/lib/libsdbus-c++.so")

find_package(SDL2 REQUIRED)
add_subdirectory(third_party/lvgl)
target_link_libraries(lvgl PUBLIC SDL2::SDL2)

add_executable(lvgl_hello_world
  src/main.cpp
  src/util/font_loader.cpp
  src/util/dbus_jivi_api.cpp
  src/util/log.cpp
  src/component/nav_bar.cpp
  src/component/home_screen.cpp
  src/component/name_editor.cpp
  src/component/light_widget.cpp
  src/component/light_toggle_widget.cpp
  src/component/light_detail_widget.cpp
  ../shared-core/client/devicemanager/DeviceManagerClient.cpp
  ../shared-core/client/devicemanager/DeviceClient.cpp
  ../shared-core/client/devicemanager/EndpointClient.cpp
  ../shared-core/client/devicemanager/ControllerClient.cpp
  ../shared-core/client/automationservice/AutomationServiceClient.cpp
)

target_include_directories(lvgl_hello_world PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../shared-core/client/devicemanager
  ${CMAKE_CURRENT_SOURCE_DIR}/../shared-core/client/automationservice
  ${CMAKE_CURRENT_SOURCE_DIR}/../shared-core/common
  ${SDBUS_INCLUDE_DIRS}
)

target_compile_definitions(lvgl_hello_world PRIVATE
  JIVI_DBUS_USE_SSH_DEFAULT=$<IF:$<BOOL:${JIVI_DBUS_USE_SSH_DEFAULT}>,1,0>
)

if(JIVI_DBUS_SSH_TARGET_DEFAULT)
  string(REPLACE "\\" "\\\\" JIVI_DBUS_SSH_TARGET_ESCAPED
         "${JIVI_DBUS_SSH_TARGET_DEFAULT}")
  string(REPLACE "\"" "\\\"" JIVI_DBUS_SSH_TARGET_ESCAPED
         "${JIVI_DBUS_SSH_TARGET_ESCAPED}")
  target_compile_definitions(lvgl_hello_world PRIVATE
    JIVI_DBUS_SSH_TARGET_DEFAULT="${JIVI_DBUS_SSH_TARGET_ESCAPED}"
  )
endif()

target_link_libraries(lvgl_hello_world PRIVATE
  lvgl::lvgl
  SDL2::SDL2
  ${SDBUS_LIBRARY}
)

add_custom_command(TARGET lvgl_hello_world POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/resource
          $<TARGET_FILE_DIR:lvgl_hello_world>/resource
  COMMENT "Copying resource directory next to lvgl_hello_world"
)

if(UNIX AND NOT APPLE)
  target_link_libraries(lvgl_hello_world PRIVATE m)
endif()

if(APPLE)
  target_link_libraries(lvgl_hello_world PRIVATE "-framework Cocoa")
endif()
