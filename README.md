# WM9M2Assignment

# Call of Dino: Tyrannosaurus Tex
WM9M2 Computer Graphics coursework: a first-person T-Rex survival game in C++ and DirectX 12.
Prithvi Sathyamoorthy Veeran (5840320)

## Running the game
Run `WM9M2Assignment/WM9M2Assignment.exe`. It must stay in that folder, next to
`Models/`, `Levels/` and the `.hlsl` shader files, which are loaded at run time.
Requires Windows 10/11 with a DirectX 12 GPU.

## Building
Open `WM9M2Assignment.slnx` in Visual Studio 2022/2026.
On older versions, open `WM9M2Assignment/WM9M2Assignment.vcxproj` directly.
Build the Release x64 configuration and run from the project folder.

## Controls
| Key | Action |
|---|---|
| Enter | Start game / play again |
| W A S D | Move |
| Mouse | Look |
| Shift | Sprint |
| Left click | Shoot |
| R | Reload |
| Esc | Quit |

## Debug and benchmark keys
| Key | Action |
|---|---|
| N | Toggle normal mapping |
| B | Toggle collision box view |
| T | Freeze / unfreeze the T-Rex |
| L | Hold to speed up the sun |
| V | Toggle vsync |
| 1 to 5 | Jump to benchmark viewpoints |
| F5 | Record a 10 s benchmark at the current view |
| F6 | Record the 30 s fly-through |

Benchmark results are written to `benchmark_summary.csv` (and `flythrough_N.csv`) next to the executable.