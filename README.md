# 3D Renderer

A small 3D renderer written in C++ and OpenGL 3.3, built to learn how graphics work.

![Screenshot](screenshot.png)

## Features

- Free-moving camera with mouse look
- Phong lighting (ambient, diffuse and specular)
- Spinning cubes, each with its own speed
- My own loader for binary STL files, with normals calculated per triangle
- Error messages for shader compile and link failures

## Controls

| Key | Action |
|---|---|
| W A S D | Move |
| Space / Left Ctrl | Up / down |
| Left Shift | Move faster |
| Mouse | Look around |
| Esc | Quit |

## Building

Needs CMake 3.20+, a C++17 compiler and Git. GLFW and GLM are downloaded on the first build.

```
cmake -S . -B build
cmake --build build
```

Run from the project folder, so the shaders and models are found:

```
.\build\Renderer.exe
```

## A problem I solved

My mesh was being destroyed after `glfwTerminate()`, so it called OpenGL functions
when there was no longer an OpenGL context. Putting it in its own scope means its
destructor runs before the window is closed.

## Limitations and next steps

- Text (ASCII) STL files are not supported yet
- Models are not automatically centred or scaled
- Share vertices and use instancing to draw many models faster

## Model credits

- [Utah teapot (solid)](https://commons.wikimedia.org/wiki/File:Utah_teapot_(solid).stl) by zzubnik (Nik Clark), CC0
- [Stanford Bunny](https://commons.wikimedia.org/wiki/File:Stanford_Bunny.stl) by MakerBot, licensed under
  [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), unmodified. Based on the Stanford University scan.