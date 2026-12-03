cmake_minimum_required(VERSION 3.10)
project(CPUScheduler)
set(CMAKE_CXX_STANDARD 17)

# Terminal version (all platforms)
add_executable(scheduler main.cpp scheduler.cpp)

# GUI version (Windows only)
if(WIN32)
    add_executable(scheduler_gui WIN32 gui.cpp ui_core.cpp scheduler.cpp)
    target_link_libraries(scheduler_gui user32 gdi32 comctl32)
endif()
