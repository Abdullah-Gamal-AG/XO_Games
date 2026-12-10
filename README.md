# XO Games

Dear ImGui desktop interface for playing the included XO variants. The project
uses the bundled Dear ImGui sources with the Win32 and OpenGL 2 backends.

## Build on Windows

Configure and build with CMake:

```powershell
cmake -S . -B build
cmake --build build --config Release
```
```
./build/xo_games.exe
```
Run `xo_games.exe` from the generated build output directory.
