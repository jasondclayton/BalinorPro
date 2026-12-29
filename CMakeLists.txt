cmake_minimum_required(VERSION 3.13)
PROJECT(balinorpro CXX C)

set(BALINORPRO_VERSION_MAJOR 1)
set(BALINORPRO_VERSION_MINOR 4)

# INDI/KStars drivers are expected under /usr/share/indi. Default there on
# Linux unless the user explicitly passed their own -DCMAKE_INSTALL_PREFIX.
if(UNIX AND NOT APPLE AND CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "Install prefix" FORCE)
endif()

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_SOURCE_DIR}/cmake_modules/")

find_package(INDI REQUIRED)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/indi_balinorpro.xml.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/indi_balinorpro.xml
)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${INDI_INCLUDE_DIR})

set(balinorpro_SRCS
    src/balinorpro.cpp
    src/indipowerinterface.cpp
)

add_executable(balinorpro ${balinorpro_SRCS})
target_link_libraries(balinorpro ${INDI_LIBRARIES})

install(TARGETS balinorpro RUNTIME DESTINATION bin)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/indi_balinorpro.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/indi)
