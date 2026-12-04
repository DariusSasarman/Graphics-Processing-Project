cmake_minimum_required(VERSION 3.20)
project(semester_project)

set(CMAKE_CXX_STANDARD 20)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)

find_package(glm CONFIG QUIET)
if(NOT glm_FOUND)
    include(FetchContent)
    FetchContent_Declare(
            glm
            GIT_REPOSITORY https://github.com/g-truc/glm.git
            GIT_TAG 1.0.1
    )
    FetchContent_MakeAvailable(glm)
endif()

add_executable(semester_project main.cpp
        Camera.cpp
        Camera.hpp
        Mesh.cpp
        Mesh.hpp
        Model3D.cpp
        Model3D.hpp
        stb_image.cpp
        stb_image.h
        tiny_obj_loader.cpp
        tiny_obj_loader.h
        Shader.cpp
        Shader.hpp
        Window.cpp
        Window.h
        SkyBox.cpp
        SkyBox.hpp
)

target_link_libraries(semester_project PRIVATE
        OpenGL::GL
        glfw
        GLEW::GLEW
        glm::glm
)

target_compile_definitions(semester_project PRIVATE GLM_ENABLE_EXPERIMENTAL)

foreach(dir shaders models textures objects)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${dir})
        add_custom_command(
                TARGET semester_project POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/${dir}
                $<TARGET_FILE_DIR:semester_project>/${dir}
        )
    endif()
endforeach()