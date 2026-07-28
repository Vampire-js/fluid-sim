cmake_minimum_required(VERSION 3.16)
project(fluid_sim_backend LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_ARCHITECTURES 89)
# --- Dependencies -----------------------------------------------------------
# websocketpp is header-only. Install with:
#   Debian/Ubuntu: sudo apt install libwebsocketpp-dev libasio-dev
#   Arch:          sudo pacman -S websocketpp asio
find_path(WEBSOCKETPP_INCLUDE_DIR websocketpp/server.hpp REQUIRED)
find_path(ASIO_INCLUDE_DIR asio.hpp REQUIRED)

find_package(Threads REQUIRED)

# --- Target -----------------------------------------------------------------
add_executable(fluid_sim
    main.cpp
    simulation.cpp
    websocker_server.cpp
    cuda/SimulationGPU.cu
    cuda/kernels/integrate.cu
    cuda/kernels/wall.cu
)

set_target_properties(fluid_sim PROPERTIES CUDA_SEPARABLE_COMPILATION ON)

target_include_directories(fluid_sim PRIVATE
    ${WEBSOCKETPP_INCLUDE_DIR}
    ${ASIO_INCLUDE_DIR}
)

# Tell websocketpp to use standalone Asio (no Boost).
target_compile_definitions(fluid_sim PRIVATE
    ASIO_STANDALONE
    _WEBSOCKETPP_CPP11_STL_
)

target_link_libraries(fluid_sim PRIVATE Threads::Threads)
