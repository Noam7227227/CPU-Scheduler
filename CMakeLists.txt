# Set the minimum required version of CMake
cmake_minimum_required(VERSION 3.10)

# Name the project and specify the language
project(CPUScheduler C)

# Set the C standard to C99
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Add standard compiler warnings to catch potential issues
add_compile_options(-Wall -Wextra)

# Define the executable name ('scheduler') and link all source files
add_executable(scheduler main.c scheduler_utils.c scheduler_engines.c)