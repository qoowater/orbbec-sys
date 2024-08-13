#  minimum required cmake version: 3.1.15 support vs2019

cmake_minimum_required(VERSION 3.1.15)
project(orbberpcl)

# find Orbbec SDK
set(OrbbecSDK_DIR "../OrbbecSDK")
find_package(OrbbecSDK REQUIRED)

add_library(${PROJECT_NAME} STATIC wrap_depth_camera.cpp depth_camera.cpp )


# add_executable(test_depth_camera test_depth_camera.cpp)
# target_link_libraries(test_depth_camera ${PROJECT_NAME} OrbbecSDK::OrbbecSDK )


target_link_libraries(${PROJECT_NAME}
  OrbbecSDK::OrbbecSDK
  )


target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
  ${OrbbecSDK_INCLUDE_DIRS}
  )

install(TARGETS ${PROJECT_NAME}
  EXPORT ${PROJECT_NAME}Targets
  RUNTIME DESTINATION bin
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  )


  INSTALL (
    DIRECTORY ${CMAKE_SOURCE_DIR}/include/
    DESTINATION cxxbridge/include
    FILES_MATCHING PATTERN "*.h*")