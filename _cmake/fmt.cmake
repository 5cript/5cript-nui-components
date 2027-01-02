# The project that uses the components can bring its own fmt.
if (NOT TARGET fmt::fmt)
    include(FetchContent)
    FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt.git
        GIT_TAG        12.0.0
    )
    FetchContent_MakeAvailable(fmt)
endif()
