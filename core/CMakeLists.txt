# scalesight_core: chord and scale logic in plain C++17.
# No JUCE here, so the unit tests build in seconds and run anywhere.
add_library(scalesight_core STATIC
    src/PitchClass.cpp
    src/Version.cpp)

target_include_directories(scalesight_core PUBLIC include)
target_compile_features(scalesight_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(scalesight_core PRIVATE /W4)
else()
    target_compile_options(scalesight_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
