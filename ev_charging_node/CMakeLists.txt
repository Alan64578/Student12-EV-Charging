cmake_minimum_required(VERSION 3.8)
project(ev_charging_node)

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

# Domain classes (no ROS dependency) - unit-testable on their own.
add_library(${PROJECT_NAME}_domain STATIC
  src/charger.cpp
  src/charging_network.cpp
  src/charging_strategy.cpp
)
target_include_directories(${PROJECT_NAME}_domain PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

# ROS 2 node executable
add_executable(ev_charging
  src/main.cpp
  src/ev_charging.cpp
)
# ament_target_dependencies() was removed in ROS 2 Lyrical; link CMake targets directly
# (works on Humble, Jazzy, Kilted and Lyrical).
target_link_libraries(ev_charging
  ${PROJECT_NAME}_domain
  smart_city_common::smart_city_common
  rclcpp::rclcpp
  ${smart_city_interfaces_TARGETS})

install(TARGETS ev_charging DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY launch config DESTINATION share/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_charger test/test_charger.cpp test/test_charging_strategy.cpp)
  target_link_libraries(test_charger ${PROJECT_NAME}_domain)
endif()

ament_package()
