cmake_minimum_required(VERSION 3.15)

project(DISTROBULK VERSION 0.1.0 LANGUAGES CXX)

add_executable(distrobulk main.cpp VideoProject.cpp Stream.cpp Spec.cpp Loader.cpp ChainBuilder.cpp PreviewBridge.cpp)
# YAML-CPP
include(FetchContent)

FetchContent_Declare(
  yaml-cpp
  GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
  GIT_TAG master # Can be a tag (yaml-cpp-x.x.x), a commit hash, or a branch name (master)
)
FetchContent_MakeAvailable(yaml-cpp)

target_link_libraries(distrobulk PRIVATE yaml-cpp::yaml-cpp) # The library or executable that require yaml-cpp library


# NLOHMANN JSON
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)

target_link_libraries(distrobulk PRIVATE nlohmann_json::nlohmann_json)
