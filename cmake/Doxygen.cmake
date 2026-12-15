function(enable_doxygen)
  option(ZYKLON_ENABLE_DOXYGEN "Enable Doxygen documentation builds" OFF)
  if(ZYKLON_ENABLE_DOXYGEN)
    find_package(Doxygen REQUIRED OPTIONAL_COMPONENTS dot)

    set(DOXYGEN_PROJECT_NAME "${PROJECT_NAME}")
    set(DOXYGEN_PROJECT_NUMBER "${PROJECT_VERSION}")
    set(DOXYGEN_PROJECT_BRIEF "${PROJECT_DESCRIPTION}")
    set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/docs/doxygen")
    set(DOXYGEN_GENERATE_HTML YES)
    set(DOXYGEN_GENERATE_LATEX NO)
    set(DOXYGEN_EXTRACT_ALL YES)
    set(DOXYGEN_RECURSIVE YES)
    set(DOXYGEN_STRIP_FROM_PATH "${PROJECT_SOURCE_DIR}")
    set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "${PROJECT_SOURCE_DIR}/README.md")
    set(DOXYGEN_MACRO_EXPANSION YES)
    set(DOXYGEN_EXPAND_ONLY_PREDEF YES)
    set(DOXYGEN_PREDEFINED
      "ZYKLON_EXPORT="
      "ZYKLON_NO_EXPORT="
      "ZYKLON_OPENGL_FINAL=final"
    )

    if(DOXYGEN_DOT_FOUND)
      set(DOXYGEN_HAVE_DOT YES)
      set(DOXYGEN_CALL_GRAPH YES)
      set(DOXYGEN_CALLER_GRAPH YES)
    endif()

    set(DOXYGEN_EXCLUDE
      "${PROJECT_SOURCE_DIR}/lib"
      "${PROJECT_SOURCE_DIR}/vendor"
      "${PROJECT_SOURCE_DIR}/build"
      "${PROJECT_SOURCE_DIR}/bin"
      "${CMAKE_BINARY_DIR}"
    )
    set(DOXYGEN_EXCLUDE_PATTERNS
      "*/lib/*"
      "*/vendor/*"
      "*/build/*"
      "*/build-*/*"
      "*/bin/*"
      "*/.git/*"
    )

    doxygen_add_docs(doxygen-docs
      "${PROJECT_SOURCE_DIR}/src/Zyklon"
      "${PROJECT_SOURCE_DIR}/docs/architecture.md"
      "${PROJECT_SOURCE_DIR}/README.md"
      COMMENT "Generating Doxygen HTML documentation for Zyklon"
    )
  endif()
endfunction()
