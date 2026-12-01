cmake_minimum_required(VERSION 3.27)
project(SALBP1_heuristics)

# Build option
option(BUILD_PYTHON_MODULE "Build Python module" ON)
option(BUILD_EXECUTABLE "Build standalone executable" ON)
include_directories(salbp1/)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0")
# Common sources
set(COMMON_SOURCES
        ALBP.cpp
        albp_solution.cpp
        salbp1/ils.cpp
        salbp1/Hoff.cpp
        salbp1/MultiHoff.cpp
        salbp1/vdls.cpp
        salbp1/salbp_basics.cpp
        salbp1/tabu.cpp
        salbp1/RepairHoff.cpp
        salbp1/RepairHoff.h
        salbp1/bb.cpp
        salbp1/bb.h
        salbp1/lbs.cpp
        salbp1/lbs.h
#        sualbsp/sualbsp.cpp
#        sualbsp/sualbsp.h
#        sualbsp/priority.cpp
#        sualbsp/priority.h
#        sualbsp/SUALBSPSol.cpp
#        sualbsp/SUALBSPSol.h

)

if(BUILD_PYTHON_MODULE)
    # Find Python and pybind11
    set(PYBIND11_FINDPYTHON ON)
include(FetchContent)
    FetchContent_Declare(
        pybind11
        GIT_REPOSITORY https://github.com/pybind/pybind11.git
        GIT_TAG        v2.13.6  # Choose the version you prefer
    )
    FetchContent_MakeAvailable(pybind11)
    # Python module sources
    set(PYTHON_SOURCES
            ${COMMON_SOURCES}
            bindings.cpp
            incomparables.cpp
            incomparables.h

    )

    # Create Python modulea
    pybind11_add_module(SALBP1_heuristics ${PYTHON_SOURCES})

    message(STATUS "Building Python module")
endif()

if(BUILD_EXECUTABLE)
    # Executable sources
    set(EXECUTABLE_SOURCES
            ${COMMON_SOURCES}
            main.cpp
    )

    # Create executable
    add_executable(SALBP1_heuristics_exe ${EXECUTABLE_SOURCES})

    message(STATUS "Building standalone executable")
endif()