cmake_minimum_required(VERSION 3.5)
project(crane_plus_examples)

# Default to C++17
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(moveit_core REQUIRED)
find_package(moveit_ros_planning_interface REQUIRED)

# yaml-cpp を探す
find_package(yaml-cpp REQUIRED)

# include ディレクトリ
include_directories(
  include
)

# command_executor ノード
add_executable(command_executor
  src/command_executor.cpp
)
target_include_directories(command_executor PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(command_executor
  yaml-cpp
)
ament_target_dependencies(command_executor
  rclcpp
  std_msgs
  moveit_core
  moveit_ros_planning_interface
)

install(TARGETS command_executor
  DESTINATION lib/${PROJECT_NAME}
)

# keyboard_commander ノード
add_executable(keyboard_commander
  src/keyboard_commander.cpp
)
target_include_directories(keyboard_commander PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
ament_target_dependencies(keyboard_commander
  rclcpp
  std_msgs
)

install(TARGETS keyboard_commander
  DESTINATION lib/${PROJECT_NAME}
)

# launch ディレクトリのファイルをインストール
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
  PATTERN "*.py"
)

# ament export
ament_package()
