# CrossMe-v1.6.0 (Graphical Edition)

A bridge crossing strategic game using a **Circular Queue (FIFO)** and **Stack (LIFO)** in C, rendered with **Raylib 6.0**.

## Features
- **Interactive 2D Scene**: Animated river, suspension bridge with health-based wear and collapse physics, and distinct Normal (`5%` damage) & Heavy (`50%` damage) characters.
- **Live Data Structure Visualizers**: Real-time Circular Queue (`front`/`rear` pointers across 7 slots) and Stack (`top` pointer tower) panels.
- **Full Game Screens**: Home menu, How to Play, About, live gameplay HUD, floating score popups, particle effects, and end-of-game Score & Rating modal (`S` to `D`).
- **Mouse & Keyboard Controls**:
  - `Space` / `1`: Cross Bridge (`+10` normal, `+20` heavy, `+30` Strategic Stack Bonus)
  - `S` / `2`: Push front person to Stack (`-2` pts)
  - `Q` / `3`: Pop top person from Stack to Queue rear (`-2` pts)
  - `R` / `4`: Move front person to Queue rear (`-3` pts)
  - `N`: Restart Game | `Esc`: Return to Home Screen

## Build Instructions (MSYS2 UCRT64 + Raylib)
```bash
gcc main.c -o CrossMe.exe -Wall -Wextra -O2 -mwindows -lraylib -lglfw3 -lopengl32 -lgdi32 -lwinmm -lm
```
