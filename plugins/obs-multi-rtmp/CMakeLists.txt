cmake_minimum_required(VERSION 3.28...3.30)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

add_library(obs-multi-rtmp MODULE)
add_library(OBS::obs-multi-rtmp ALIAS obs-multi-rtmp)

target_sources(obs-multi-rtmp PRIVATE 
    obs-multi-rtmp.cpp
    multi-rtmp-output.cpp
    multi-rtmp-output.h
    multi-rtmp-config.cpp
    multi-rtmp-config.h
)

target_link_libraries(obs-multi-rtmp PRIVATE 
    OBS::libobs 
    OBS::frontend-api
    Qt6::Widgets
    Qt6::Core
    $<$<PLATFORM_ID:Windows>:OBS::w32-pthreads>
)

if(OS_WINDOWS)
  configure_file(cmake/windows/obs-module.rc.in obs-multi-rtmp.rc)
  target_sources(obs-multi-rtmp PRIVATE obs-multi-rtmp.rc)
endif()

set_target_properties_obs(obs-multi-rtmp PROPERTIES FOLDER plugins PREFIX "")

