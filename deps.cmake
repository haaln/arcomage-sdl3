INCLUDE(FetchContent)

# SDL3
MESSAGE(STATUS "Fetching SDL3 from github.")
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_PROGRESS      TRUE
    GIT_TAG           d94cd1efad89953a360bcd8835a066104da00003
    OVERRIDE_FIND_PACKAGE
)
FetchContent_MakeAvailable(SDL3)

# SDL3_image
MESSAGE(STATUS "Fetching SDL3_image from github.")
FetchContent_Declare(
    SDL3_image
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
    GIT_TAG           release-3.2.4
    GIT_PROGRESS      TRUE
    OVERRIDE_FIND_PACKAGE
)
FetchContent_MakeAvailable(SDL3_image)

# SDL3_ttf
MESSAGE(STATUS "Fetching SDL3_ttf from github.")
FetchContent_Declare(
    SDL3_ttf
    GIT_REPOSITORY    https://github.com/libsdl-org/SDL_ttf
    GIT_TAG           release-3.2.2
    GIT_PROGRESS      TRUE
    OVERRIDE_FIND_PACKAGE
)
FetchContent_MakeAvailable(SDL3_ttf)

# SDL3_mixer
MESSAGE(STATUS "Fetching SDL3_mixer from github.")
FetchContent_Declare(
    SDL3_mixer
    GIT_REPOSITORY    https://github.com/libsdl-org/SDL_mixer
    GIT_TAG           80662c55ec29ffbcd30185d63166d1807795863f
    GIT_PROGRESS      TRUE
    OVERRIDE_FIND_PACKAGE
)
FetchContent_MakeAvailable(SDL3_mixer)

# Tracy
IF(USE_TRACY)
    MESSAGE(STATUS "Fetching Tracy from github.")
    FetchContent_Declare(
        tracy
        GIT_REPOSITORY    https://github.com/wolfpld/tracy.git
        GIT_TAG           master
        GIT_PROGRESS      TRUE
        GIT_SHALLOW       TRUE
    )
    FetchContent_MakeAvailable(tracy)
ENDIF()

