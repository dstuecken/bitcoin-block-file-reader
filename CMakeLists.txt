cmake_minimum_required(VERSION 3.20)
project(BitcoinIndexParser VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-rtti")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# FetchContent for external dependencies
include(FetchContent)

# nlohmann_json
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# Find required packages
find_package(Threads REQUIRED)

# LevelDB - use manual finding to avoid package config issues
find_path(LEVELDB_INCLUDE_DIR leveldb/db.h
    HINTS /opt/homebrew/include /usr/local/include /usr/include
)
find_library(LEVELDB_LIBRARY
    NAMES leveldb libleveldb
    HINTS /opt/homebrew/lib /usr/local/lib /usr/lib /usr/lib/x86_64-linux-gnu
)
find_library(SNAPPY_LIBRARY
    NAMES snappy
    HINTS /opt/homebrew/lib /usr/local/lib /usr/lib
)

if(LEVELDB_INCLUDE_DIR AND LEVELDB_LIBRARY)
    message(STATUS "Found LevelDB: ${LEVELDB_LIBRARY}")
    if(SNAPPY_LIBRARY)
        message(STATUS "Found Snappy: ${SNAPPY_LIBRARY}")
    endif()
else()
    message(FATAL_ERROR "LevelDB not found. Please install LevelDB (e.g., brew install leveldb or apt-get install libleveldb-dev)")
endif()

# Main executable
include_directories(src/bitcoin_lib)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/config.cpp
    src/commands/command_manager.cpp
    src/commands/getblock_command.cpp
    src/commands/getblockcount_command.cpp
    src/commands/getindexinfo_command.cpp
    src/commands/getrawtransaction_command.cpp
    src/commands/height_command.cpp
    src/commands/listblocks_command.cpp
    src/commands/verifyindex_command.cpp
    src/bitcoin_lib/bitcoin_chain.cpp
    src/bitcoin_lib/bitcoin_core_block_reader.cpp
    src/bitcoin_lib/bitcoin_serialize.cpp
    src/bitcoin_lib/bitcoin_transaction.cpp
    src/bitcoin_lib/block_index_db.cpp
    src/bitcoin_lib/block_parser.cpp
    src/bitcoin_lib/difficulty.cpp
    src/bitcoin_lib/flatfile.cpp
    src/bitcoin_lib/cached_env.cpp
    src/bitcoin_lib/index_manager.cpp
    src/bitcoin_lib/leveldb_config.cpp
    src/bitcoin_lib/sha256.cpp
    src/bitcoin_lib/transaction_formatter.cpp
    src/bitcoin_lib/tx_index_db.cpp
    src/bitcoin_lib/util/fs_helpers.cpp
    src/bitcoin_lib/util/fs.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/bitcoin_lib
    ${CMAKE_SOURCE_DIR}/src/commands
    ${LEVELDB_INCLUDE_DIR}
    ${nlohmann_json_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME}
    ${LEVELDB_LIBRARY}
    ${SNAPPY_LIBRARY}
    Threads::Threads
    nlohmann_json::nlohmann_json
)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")

if(APPLE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-unused-parameter")
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "bitcoin-index-parser"
)

# Installation rules
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)