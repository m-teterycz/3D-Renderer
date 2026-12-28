# 3D Renderer

An STL model viewer written in C++ and OpenGL 3.3, built to learn how graphics work.

![Screenshot](screenshot.png)

## Features

- Opens binary and ASCII STL files, using my own loaders
- Centres and scales any model to fit on screen
- Free-moving camera with mouse look
- Phong lighting (ambient, diffuse and specular)
- Error messages for missing files and shader compile and link failures

## Building

Needs CMake 3.20+, a C++17 compiler and Git. GLFW and GLM are downloaded on the first build.

```
cmake -S . -B build
cmake --build build
```

## Usage

Open the default model (the Stanford Bunny):

```
.\build\Renderer.exe
```

Open your own file:

```
.\build\Renderer.exe path\to\model.stl
```

You can also drag an STL file onto `Renderer.exe` in File Explorer.

## Controls

| Key | Action |
|---|---|
| W A S D | Move |
| Space / Left Ctrl | Up / down |
| Left Shift | Move faster |
| Mouse | Look around |
| Esc | Quit |

## Problems I solved

**Slow binary loading.** I was using `seekg` to skip unused bytes, twice per triangle.
Reading those bytes into a throwaway buffer took loading the bunny (112,402 triangles)
from roughly 440 ms to under 70 ms. (In a seperate benchmark loading test)

**Slow ASCII loading.** Parsing each line with a string stream took about 3 seconds for
the bunny. Switching to `std::from_chars` brought it to about 0.2 seconds. (In a seperate benchmark loading test)

**Crash-prone cleanup.** My mesh was being destroyed after `glfwTerminate()`, so it called
OpenGL functions with no OpenGL context. Putting it in its own scope fixed this.

## Limitations and next steps

- Colours are random per triangle
- Flat shading only
- Models are assumed to be Z-up

## Model credits

- [Utah teapot (solid)](https://commons.wikimedia.org/wiki/File:Utah_teapot_(solid).stl) by zzubnik (Nik Clark), CC0
- [Stanford Bunny](https://commons.wikimedia.org/wiki/File:Stanford_Bunny.stl) by MakerBot, licensed under
  [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), unmodified. Based on the Stanford University scan.