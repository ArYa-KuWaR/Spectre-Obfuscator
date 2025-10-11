cmake_minimum_required(VERSION 3.13.4)
project(MyObfuscator)

find_package(LLVM REQUIRED CONFIG
    HINTS "/home/shardul0x/llvm-project/build")

include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

add_library(LLVMMyObfuscator MODULE
    src/MyObfuscatorPlugin.cpp
    src/StringEncryptionPass.cpp
    src/BCFPass.cpp
    src/BogusCodePass.cpp
)

target_link_libraries(LLVMMyObfuscator PRIVATE LLVM)
set_target_properties(LLVMMyObfuscator PROPERTIES LINK_FLAGS "-Wl,-undefined-version")
