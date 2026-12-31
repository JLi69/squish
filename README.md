![Squish](media/squish_title_large.png)

A roguelike in which you push blocks around to squish enemies.
Work in progress.

## Build

### Linux

Install [glfw](https://www.glfw.org/), [glm](https://github.com/g-truc/glm)
and [OpenAL](https://github.com/kcat/openal-soft).

To do this on a Debian based system:

```
sudo apt install libglfw3-dev libopenal1 libglm-dev
```

You might also need to install the mesa dev package: `sudo apt install mesa-common-dev`.

Then to compile:

```
git clone https://github.com/JLi69/squish
cd squish/
# Build the debug version
make -j$(nproc) # Build on multiple threads to speed up compile time
# Build the release version
make release -j$(nproc)
```

### Windows

Install [MinGW-w64](https://www.mingw-w64.org/).

Make sure `git` is installed and open Git Bash.

Build and install GLFW for MinGW and ensure the glm header files are in your 
include path.

Download OpenAL's most recent [release](https://github.com/kcat/openal-soft/releases).
Put the DLL file (make sure it is renamed to `OpenAL32.dll`) in your link path and 
also ensure all of the header files are in your include path.

Then to compile:

```
git clone https://github.com/JLi69/squish
cd squish/
# Build the debug version
mingw32-make -j$(nproc)
# Build the release version
mingw32-make release -j$(nproc)
```
