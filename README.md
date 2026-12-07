# Autumn Walk

A small C++ and OpenGL 3D scene: explore an autumn forest path with a walking character, animated trees, gas lamps, and a skybox. The scene includes day/night lighting, shadows, and fog.

## Here's how it looks

<img width="1023" height="773" alt="image" src="https://github.com/user-attachments/assets/0b9bac3b-03a7-4be6-a3ce-af4ed7f8a957" />

## Build and run

Requires CMake 3.20+, a C++20 compiler, OpenGL, GLFW, and GLEW. GLM is found on your system or fetched by CMake.

```sh
cmake -S . -B build
cmake --build build
./build/semester_project
```

## Controls

- **W / A / S / D** — move; **mouse** — look around
- **1** — toggle wireframe; **2** — toggle point view
- **3** — rotate the sun; **4** — toggle lamp lighting
- **5** — rotate the trees; **Esc** — quit
