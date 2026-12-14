# Revolutionary 0.7 · The Return Fare

A local Windows Development build made with Unreal Engine 5.9. You lead Alder Brook, a Massachusetts village whose households and company depend on the same food, workers and promises.

Extract the whole game folder and open `Revolutionary.exe`. Keep its neighboring folders together. Press **Enter** to begin, or **F9** to continue your saved chapter.

## Give Jonas a new job

Start a fresh chapter with **Enter**, then press **J** for **Jobs**. The Work Book stops the clock while you plan. Use the left and right arrows to change plots. The timber yard is the building called **Lumber** on the command desk.

1. Choose plot 3, the timber yard. Release one worker with the minus key. A place opens at the yard.
2. Choose plot 1, the farm. Release the last hand. Watch the food forecast fall by 0.22 per second. **Jonas Fiske** should now be first in line for work.
3. Go back to plot 3. Fill the opening with the equals key. Look for Jonas in the last position. Press **J** again to see the yard. **Esc** closes the book without moving the camera.
4. In command view, press **F5** to save and **F9** to reload. Reopen **J**, select plot 3 and check **The named shift** for Jonas in place 4. The roof can hide a worker walking along the side of the shed. Rotate the camera with the arrow keys after closing the book. The roster identifies everyone on shift.
5. Close the book with **Esc**. Recruit a local with **R** to see the next available villager join the company under their own name.

Each house brings four more civilians. When the village runs short of labor, earlier plots fill first. Someone released from one crew can go straight to another opening. A workshop can have a full crew and still lack inputs. Check the forecast before drawing workers from the timber yard.

## Play the chapter

1. **Feed the arrivals.** Press **1** to open a farm on the next village plot. Press **N** and read “A name in flour.” Each proposal shows its cost and the people whose loyalty changes. Choose **1** or **2**.
2. **Meet your company.** Press **I** to read the companions’ records. Use **Q/E** to browse and **Esc** to return. Recruit one person with **R** for a local or **T** for an outside volunteer. A local recruit removes one civilian worker. An outsider costs more money.
3. **Settle the unpaid promises.** Open **N** again for the wage dispute, make your choice, then return for the teamster’s fare. These decisions spend real village stores and leave a record with the people involved.
4. **Follow the wagon.** Close the book and watch the wagon travel toward the far-bank camp. Watch **Camp**, **Wagon** and **Cargo** in **Field command** on the right. When the wagon says **Held for petition**, press **X** to open the blocking petition. Once the road is clear, **X** toggles the route instead. When the wagon reaches the camp, open **N** for the waiting families. A paid passage can briefly hold the road. Books and council screens hold time while you read.
5. **Stand with your officers.** Follow the objective strip, use **C** to send the company to the crossing, and press **B** when ready to begin the defense. **Tab** enters Nathaniel Mercer’s view. Walk with **WASD**, look with the mouse, then press **Tab** again to return overhead. **Space** pauses and **Z** slows the action.
6. **Keep the consequences.** Press **F5** to save. After the defense, the petitions lead into repairs and a decision about an independent command. If the village falls, open **N** and follow the recovery ledger. Surviving people and carried stores still matter.

During the opening defense **N** changes from **Petitions** to **Retreat**. It opens the ledger for review. **Esc** closes it and continues the defense. **Y** commits to a withdrawal while the village remains friendly. **U** abandons the village and regroups at the ridge, cutting off your access to its stores.

The keys shown on a book or button apply to that screen. Number keys choose proposals while a petition is open and build when you return to command view.

| Control | Action |
| --- | --- |
| WASD, left Shift | Move the overhead camera or officer, hold Shift to move faster |
| Mouse wheel | Zoom the overhead view |
| Left / right arrows | Rotate the overhead view around the village |
| Up / down arrows | Tilt the overhead view |
| Home | Reset the overhead camera position, zoom, rotation and angle |
| Right mouse button | Send the company toward a point on the ground from command view |
| Tab | Enter the lieutenant’s view or return to command |
| Q | Enter the sergeant’s view from command, switch officers while in person |
| 1 / 2 / 3 / 4 | Build farm / lumber works / workshop / house on the next open plot |
| R / T | Recruit a local / outside volunteer |
| J | Open the work book or show the selected site in command view |
| Left / right in the book | Browse plots |
| Up / down in the book | Inspect the named places on a shift |
| Minus / equals in the book | Release / assign one hand |
| N | Open petitions, the retreat decision during defense, or the recovery ledger |
| I / P | Open service records / company and council |
| Esc | Close the current book or return from officer view |
| C / H | Order the company to the crossing / depot |
| V | Cycle the supply priority |
| X | Open a blocking petition, or suspend/resume an available supply route |
| B | Begin the available defense or recovery return |
| Space / Z | Pause/resume / toggle quarter-speed time |
| F5 / F9 / Shift + F9 | Save / load latest / load previous save |
| F10 | Toggle clean view with the HUD and command desk hidden |
| Alt + F4 | Close the game |

For a clear view of the village, close any book, choose your pause or slow setting, then press **F10**. Clean view disables desk actions and ground orders. Camera controls remain available and the simulation keeps its chosen pace. Press **F10** again to restore the desk before issuing orders, saving or changing the time controls.

On a 4K display, use **Play 4K.cmd** for the 3840 × 2160 ultra preset. **Play 1440p.cmd** requests 2560 × 1440 with the same quality settings, which gave steadier frame times on the test PC. Open `Revolutionary.exe` directly for the standard launch. Keep both launchers beside the executable when moving the game folder.

## Saves

This version writes two new rotating slots. If both are absent, **F9** can read an older Unreal chapter in the same save location. **F5** keeps the older slots intact. If a new slot is damaged, the game checks its partner before reporting a problem. It will never replace an unreadable or future-format record automatically.

This build contains one village chapter, six petitions and a recovery branch. Construction uses fixed plots. The personal company supports up to 100 people, and commissioned companions take six volunteers into an independent command. First-person play currently provides officer movement and command. Defense resolves through a timed holding-and-supply calculation that can wound companions. The larger colonial world, large battles and full family campaign remain in development. Unreal saves belong to this build’s save system and are separate from the Godot and OpenGL versions.
