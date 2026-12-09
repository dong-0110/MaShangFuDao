set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-pointer-to-int-cast")
aux_source_directory(. DSA_SRCS)
add_library(dsa OBJECT ${DSA_SRCS})