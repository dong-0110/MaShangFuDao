set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-unused-result")

# 指定生成目标
set(ARMCompiler "ARMCompiler")
set(LLVMCompiler "LLVMCompiler")
add_executable(${ARMCompiler} ARMCompiler.c)
add_executable(${LLVMCompiler} LLVMCompiler.c)

# 添加链接库
target_link_libraries(${ARMCompiler} PUBLIC
  arm
  dsa
  frontend
  pass
  print
)
target_link_libraries(${LLVMCompiler} PUBLIC
  dsa
  frontend
  llvm
  pass
  print
)

# 安装
install(TARGETS ${ARMCompiler}
  RUNTIME DESTINATION bin
  COMPONENT ${ARMCompiler})
install(TARGETS ${LLVMCompiler}
  RUNTIME DESTINATION bin
  COMPONENT ${LLVMCompiler})