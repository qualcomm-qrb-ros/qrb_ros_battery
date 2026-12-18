cmake_minimum_required(VERSION 3.20)
project(qrb_ros_battery VERSION 2.0.0)

# Default to C17
if(NOT CMAKE_C_STANDARD)
  set(CMAKE_C_STANDARD 17)
  set(CMAKE_C_STANDARD_REQUIRED ON)
endif()

# Default to C++20
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake_auto REQUIRED)
ament_auto_find_build_dependencies()

find_package(PkgConfig REQUIRED)
# libdbus-1-dev
pkg_search_module(DBUS REQUIRED dbus-1)

include_directories(
  include
  ${DBUS_INCLUDE_DIRS}
)

ament_auto_add_executable(battery_node
  src/battery_node.cpp
)

target_link_libraries(battery_node
  ${DBUS_LIBRARIES}
)

ament_auto_package()

