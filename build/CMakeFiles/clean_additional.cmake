# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles\\cpp14-tcp-qt-client_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\cpp14-tcp-qt-client_autogen.dir\\ParseCache.txt"
  "cpp14-tcp-qt-client_autogen"
  )
endif()
