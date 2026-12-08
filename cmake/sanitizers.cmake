add_library(pcp_sanitizers INTERFACE)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
  target_compile_options(pcp_sanitizers INTERFACE
    -fsanitize=address
    -fno-omit-frame-pointer)
  target_link_options(pcp_sanitizers INTERFACE -fsanitize=address)
elseif(CMAKE_C_COMPILER_ID MATCHES "MSVC")
  target_compile_options(pcp_sanitizers INTERFACE
    /fsanitize=address
    /Zi)
else()
  message(
    WARNING
    "No known sanitizer flags set for compiler: ${CMAKE_C_COMPILER_ID}")
endif()
