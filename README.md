# Arduino Arcade

An Arduino Nano arcade with an ST7735 TFT, three buttons, and an optional Windows simulator that runs the same sketch. On 64-bit Windows, install Python 3 with Tkinter and Zig, run **Rebuild.cmd** once, then open **Play.cmd**.

| Action | Simulator | Nano |
| --- | --- | --- |
| Left | Left arrow | D2 |
| Action | Space or Enter | D3 |
| Right | Right arrow | D4 |
| Return to menu | Both arrows together | D2 and D4 together |

Wire each momentary button between its assigned pin and GND. The sketch enables the internal pull-ups.

Use Left and Right to browse all 16 games, then press Action to start. Hold a direction for continuous movement where supported.

| Game | How to play |
| --- | --- |
| Flappy Bird | Tap Action to flap. Fly through the gaps to score. |
| Pong | Move the paddle with Left and Right. Press Action to serve and keep the ball in play. |
| Breakout | Press Action to serve. Move the paddle to clear all 40 bricks. Hitting the ball near a paddle edge sends it out at a sharper angle. |
| Car Game | Tap Left or Right to change lanes and avoid traffic. |
| Space Invaders | Steer with Left and Right; hold Action to fire. Clear each wave before it reaches the ship. |
| Tic Tac Toe | Use Left and Right to pick a square and Action to place your X. You move first. |
| Snake | Left and Right turn relative to the snake's heading. Eat the coral food and avoid the walls and your tail. |
| Dino Runner | Tap Action to jump over obstacles. |
| Simon Says | Watch the pads flash, then repeat the sequence with Left, Action, and Right. |
| Crossy Road | Tap Left or Right to dodge sideways and Action to hop forward. Hops have a cooldown; each hop scrolls in a new lane. One-block cars alternate with two-block trucks, all moving left to right with varied speeds and spacing. |
| Memory Match | Pick cards with Left and Right, then flip with Action. Find all six pairs. |
| Lights Out | Pick a tile with Left or Right, then press Action to toggle it and its neighbors. Clear the board within 15 presses. |
| Reaction Timer | Wait for green and GO, then press Action. An early press ends the round. |

| Stacker | Press Action to drop the moving bar. Overhang falls away. Reach the top at 16 rows. |
| Tetris | Tap Left or Right to move the falling piece and Action to rotate it. Fill a row to clear it. |
| Pac-Man | Left and Right turn relative to your heading; Action reverses. Collect every pellet before the ghost catches you. |

Flappy Bird, Pong, Breakout, Car Game, and Space Invaders save separate personal bests to EEPROM (virtual EEPROM in `eeprom.bin` in the simulator). Reaction Timer keeps a best time for the current session.

To test a sketch change, edit `Arcade/Arcade.ino`, close the simulator, run **Rebuild.cmd**, and launch it again. Put Zig on PATH or pass `-Compiler "C:\path\to\zig.exe"` to **Rebuild.ps1**. The simulator approximates the Nano's display and timing; button bounce and electrical behavior still need hardware testing.

For a classic ATmega328P Nano, open Arcade/Arcade.ino in the Arduino IDE,
select Arduino Nano and the appropriate processor and port, then Verify or
Upload. Install the Arduino AVR core, Adafruit GFX and Adafruit ST7735 libraries
if needed. No custom compiler flags are required.

Build-Nano.ps1 compiles application firmware with arduino-cli on PATH and writes the result into nano-build.
The script does not upload anything.
