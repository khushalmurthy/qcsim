# Locate OpenMP. On macOS, Apple Clang ships without libomp, so point
# FindOpenMP at Homebrew's keg-only libomp when it is installed.

if(APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  set(_qcsim_libomp_prefix "")
  find_program(_qcsim_brew brew)
  if(_qcsim_brew)
    execute_process(
      COMMAND "${_qcsim_brew}" --prefix libomp
      OUTPUT_VARIABLE _qcsim_libomp_prefix
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
      RESULT_VARIABLE _qcsim_brew_result)
    if(NOT _qcsim_brew_result EQUAL 0)
      set(_qcsim_libomp_prefix "")
    endif()
  endif()
  if(NOT _qcsim_libomp_prefix)
    foreach(_p /opt/homebrew/opt/libomp /usr/local/opt/libomp)
      if(EXISTS "${_p}/include/omp.h")
        set(_qcsim_libomp_prefix "${_p}")
        break()
      endif()
    endforeach()
  endif()

  if(_qcsim_libomp_prefix AND EXISTS "${_qcsim_libomp_prefix}/include/omp.h")
    set(OpenMP_CXX_FLAGS "-Xclang -fopenmp -I${_qcsim_libomp_prefix}/include" CACHE STRING "")
    set(OpenMP_CXX_LIB_NAMES "omp" CACHE STRING "")
    set(OpenMP_omp_LIBRARY "${_qcsim_libomp_prefix}/lib/libomp.dylib" CACHE FILEPATH "")
  endif()
endif()

find_package(OpenMP COMPONENTS CXX)
