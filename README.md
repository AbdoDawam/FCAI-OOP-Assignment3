# XO Board Games (Console & Windows GUI)

A collection of 12 Tic-Tac-Toe variants built on top of `framework/BoardGame_Framework.h`, playable from either a **Windows GUI** or a **console menu**.

## Folder Structure

```text
.
├── framework/
│   ├── BoardGame_Framework.h   # Core board, player, move, UI, and game engine templates
│   └── XO-Windows.cpp          # Original single-game Win32 example
├── games/                      # One folder per game (.h + .cpp)
│   ├── Diamond/
│   ├── FiveByFive/
│   ├── FourByFour/
│   ├── FourInARow/
│   ├── Infinity/
│   ├── Memory/
│   ├── Misere/
│   ├── Numerical/
│   ├── Pyramid/
│   ├── SUS/
│   ├── WordXO/
│   └── XO/
├── gui/
│   ├── GuiGame.h               # Bridge interface between the framework and the GUI
│   ├── GameCatalog.cpp         # Adapters and metadata for all 12 games
│   └── Gui_Main.cpp            # Win32 + GDI application (welcome screen, modals, boards)
├── main.cpp                    # Console menu for all 12 games
└── dic.txt                     # 3-letter word dictionary used by Word Tic-Tac-Toe
```

## Included Games

| # | Game | Board | Modes |
|---|------|-------|-------|
| 1 | Classic X-O | 3x3 | Player vs Player, Computer, **Smart AI** |
| 2 | Misere Tic-Tac-Toe | 3x3 | Player vs Player, Computer |
| 3 | Diamond Tic-Tac-Toe | 7x7 diamond | Player vs Player, Computer |
| 4 | SUS | 3x3 | Player vs Player, Computer, **Smart AI** |
| 5 | Four in a Row | 6x7 (X / O) | Player vs Player, Computer, **Smart AI** |
| 6 | 4x4 Tic-Tac-Toe | 4x4 | Player vs Player, Computer |
| 7 | 5x5 Tic-Tac-Toe | 5x5 | Player vs Player, Computer |
| 8 | Infinity Tic-Tac-Toe | 3x3 | Player vs Player, Computer |
| 9 | Memory Tic-Tac-Toe | 3x3 | Player vs Player, Computer |
| 10 | Numerical Tic-Tac-Toe | 3x3 | Player vs Player, Computer |
| 11 | Pyramid Tic-Tac-Toe | 3x5 pyramid | Player vs Player, Computer |
| 12 | Word Tic-Tac-Toe | 3x3 | Player vs Player, Computer |

---

## How to Build and Run the GUI

### Requirements
- **Windows**
- **MinGW-w64 (`g++`)** with C++17 support in your `PATH` (for example via MSYS2, WinLibs, or Code::Blocks MinGW)
- No external libraries are required (uses built-in Windows GDI `-lgdi32`).

### Step 1: Open a terminal in the project root folder
Make sure your terminal's working directory is this folder (the one containing `gui/`, `games/`, `framework/`, and `dic.txt`).

### Step 2: Compile the GUI

**Option A — Works in Command Prompt (CMD), PowerShell, and Git Bash:**
```bash
g++ -std=c++17 -O2 -mwindows -o BoardGamesGUI.exe gui/Gui_Main.cpp gui/GameCatalog.cpp games/Diamond/Diamond-Tic-Tac-Toe.cpp games/FiveByFive/FiveByFiveXO.cpp games/FourByFour/FourByFour_Game.cpp games/FourInARow/Four-in-a-row.cpp games/Infinity/InfinityXO.cpp games/Memory/Memory-tic-tac-toe.cpp games/Misere/Misere-Tic-Tac-Toe.cpp games/Numerical/Numerical_Game.cpp games/Pyramid/Pyramid_Game.cpp games/SUS/SUS-Tic-Tac-Toe.cpp games/WordXO/WordXO.cpp games/XO/XO_Game.cpp -lgdi32
```

**Option B — Shorter command in PowerShell:**
```powershell
$src = (Get-ChildItem gui,games -Recurse -Filter *.cpp | ForEach-Object FullName)
g++ -std=c++17 -O2 -mwindows -o BoardGamesGUI.exe @src -lgdi32
```

> **Tip:** If you want a standalone executable that does not need MinGW DLLs on other machines, add `-static` to the `g++` command.

### Step 3: Run the GUI
- In **PowerShell / Git Bash**:
  ```powershell
  .\BoardGamesGUI.exe
  ```
- In **Command Prompt (CMD)**:
  ```cmd
  BoardGamesGUI.exe
  ```

> **Note:** Run the executable from the project root folder (or keep `dic.txt` next to `BoardGamesGUI.exe`) so **Word Tic-Tac-Toe** can load its dictionary.

### Using the GUI
1. On the welcome screen, click any of the 12 game cards.
2. In the pop-up modal, choose the mode:
   - **Player vs Player**
   - **Player vs Computer** (random moves)
   - **Player vs Smart AI** (shown automatically for games that have a Smart AI: Classic X-O, SUS, and Four in a Row)
3. Play directly on the board. Use **Restart** to replay or **< Menu** to return to the game selection screen.

---

## How to Build and Run the Console Version

```bash
g++ -std=c++17 -O2 -o ConsoleGames.exe main.cpp games/Diamond/Diamond-Tic-Tac-Toe.cpp games/FiveByFive/FiveByFiveXO.cpp games/FourByFour/FourByFour_Game.cpp games/FourInARow/Four-in-a-row.cpp games/Infinity/InfinityXO.cpp games/Memory/Memory-tic-tac-toe.cpp games/Misere/Misere-Tic-Tac-Toe.cpp games/Numerical/Numerical_Game.cpp games/Pyramid/Pyramid_Game.cpp games/SUS/SUS-Tic-Tac-Toe.cpp games/WordXO/WordXO.cpp games/XO/XO_Game.cpp
```

Then run:
```powershell
.\ConsoleGames.exe
```
