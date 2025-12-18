set(BITCOIN_SOURCES
        bitcoin/uint256.cpp
        bitcoin/arith_uint256.cpp
        bitcoin/hash.cpp
        bitcoin/crypto/sha256.cpp
        bitcoin/crypto/ripemd160.cpp
        bitcoin/primitives/block.cpp
        bitcoin/primitives/transaction.cpp
        bitcoin/serialize.cpp
        bitcoin/streams.cpp
)

add_library(bitcoin_core STATIC ${BITCOIN_SOURCES})

target_include_directories(bitcoin_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/bitcoin
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(bitcoin_core PUBLIC cxx_std_17)