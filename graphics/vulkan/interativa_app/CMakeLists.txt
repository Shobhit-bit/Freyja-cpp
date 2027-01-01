# goes to src/app/CMakeLists.txt  (replace the old one)
find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(volk CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(glslang CONFIG REQUIRED)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)
add_executable(vkdemo main.cpp
    ${IMGUI_DIR}/imgui.cpp ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp ${IMGUI_DIR}/imgui_widgets.cpp)
target_compile_features(vkdemo PRIVATE cxx_std_20)
target_include_directories(vkdemo PRIVATE ${IMGUI_DIR} ${CMAKE_SOURCE_DIR}/third_party/stb ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(vkdemo PRIVATE glfw glm::glm volk::volk assimp::assimp
    glslang::glslang glslang::SPIRV glslang::glslang-default-resource-limits Vulkan::Vulkan)
