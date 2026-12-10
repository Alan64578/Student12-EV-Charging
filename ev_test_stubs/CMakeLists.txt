# AI-assisted (Claude, Opus 5.5) - see AI Usage section 'Test stand-ins for Students 8, 9 and 10' in the report
# Whole file. Test tool only, not part of the submitted node.
cmake_minimum_required(VERSION 3.8)
project(ev_test_stubs)

# TEST TOOLS ONLY - stand-ins for Students 8, 9 and 10 so ev_charging can be tested
# on its own. Not part of the ev_charging_node package.

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(smart_city_interfaces REQUIRED)
find_package(smart_city_common REQUIRED)

foreach(stub grid_stub demand_stub parking_stub)
  add_executable(${stub} src/${stub}.cpp)
  # Link CMake targets directly (ament_target_dependencies() was removed in Lyrical).
  target_link_libraries(${stub}
    smart_city_common::smart_city_common
    rclcpp::rclcpp
    ${smart_city_interfaces_TARGETS})
  install(TARGETS ${stub} DESTINATION lib/${PROJECT_NAME})
endforeach()

install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})

ament_package()
