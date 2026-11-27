cmake_minimum_required(VERSION 3.16)
project(procgen CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

add_executable(procgen
  src/main.cpp
  src/Shader.cpp
  src/Texture.cpp
  src/Mesh.cpp
  src/Node.cpp
  src/Camera.cpp
  src/ObjLoader.cpp   # optionnel : à retirer si vous n'importez pas d'OBJ
)
target_include_directories(procgen PRIVATE src)
target_link_libraries(procgen PRIVATE OpenGL::GL GLEW::GLEW glfw glm::glm)
target_compile_definitions(procgen PRIVATE SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders/")
if(MSVC)
  target_compile_options(procgen PRIVATE /W4)
else()
  target_compile_options(procgen PRIVATE -Wall -Wextra)
endif()


set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/externals/imgui-master")

target_sources(procgen PRIVATE
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(procgen PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)


target_include_directories(procgen PRIVATE src ${IMGUI_DIR} ${IMGUI_DIR}/backends )

target_link_libraries(procgen PRIVATE OpenGL::GL GLEW::GLEW glfw glm::glm)

target_compile_definitions(procgen PRIVATE SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders/")

if(MSVC)
    target_compile_options(procgen PRIVATE /W4)
else()
    target_compile_options(procgen PRIVATE -Wall -Wextra)
endif()





# # --- ImGui optionnel : cmake -DUSE_IMGUI=ON -DIMGUI_DIR=/chemin/vers/imgui ---
# option(USE_IMGUI "Activer le panneau de réglages ImGui" OFF)
# if(USE_IMGUI)
#   set(IMGUI_DIR "" CACHE PATH "Dossier racine d'ImGui")
#   target_sources(procgen PRIVATE
#     ${IMGUI_DIR}/imgui.cpp ${IMGUI_DIR}/imgui_draw.cpp
#     ${IMGUI_DIR}/imgui_tables.cpp ${IMGUI_DIR}/imgui_widgets.cpp
#     ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
#     ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp)
#   target_include_directories(procgen PRIVATE ${IMGUI_DIR} ${IMGUI_DIR}/backends)
#   target_compile_definitions(procgen PRIVATE USE_IMGUI)
# endif()