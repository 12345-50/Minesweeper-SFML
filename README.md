# Minesweeper (C++ / SFML)

Classic Minesweeper built with **C++17** and **SFML 2.6**.

## Features
- Left-click reveal, right-click flag
- Flood-fill for empty tiles, quick reveal (number chord)
- Presets: Easy / Medium / Hard + **Custom**
- RFR mode, Hardcore mode
- Settings: V-Sync, tile size, brightness

## Build — Windows (MSVC + CMake)
1) Install **SFML 2.6.2** to `C:\Libraries\SFML-2.6.2`
2) Open **x64 Native Tools Command Prompt for VS 2022**
3) Configure + build:
   ```bat
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
     -DCMAKE_BUILD_TYPE=Release ^
     -DSFML_DIR=C:\Libraries\SFML-2.6.2\lib\cmake\SFML
   cmake --build build --config Release -j 8
