# Fatality Menu

A standalone recreation of the purple **Fatality CS2** menu for Windows. Built in C++17 with Dear ImGui and Direct3D 11, it recreates the six tabs, custom controls, popups and theme switcher in a draggable 848 × 588 window.

**UI demo only.** The controls update local state. The app runs offline, makes no connection to CS2 or an account service, and never executes Lua scripts. The account, inventory and script list use sample data.

[Previews](#previews) · [Build and run](#build-and-run) · [Controls](#controls) · [Tests](#tests) · [Source guide](#source-guide)

## Previews

Click any screenshot to see it at native resolution.

| Rage | Legit |
| --- | --- |
| [![Rage tab with group selection and three settings panels](previews/Rage.png)](previews/Rage.png) | [![Legit tab with sliders, dropdowns and checkboxes](previews/Legit.png)](previews/Legit.png) |
| **Visuals** | **Misc** |
| [![Visuals tab showing the Enemy page and mascot preview](previews/Enemy.png)](previews/Enemy.png) | [![Misc tab showing the theme and display scale selectors](previews/Misc.png)](previews/Misc.png) |
| **Lua** | **Skins** |
| [![Lua tab with two mock script entries](previews/Lua.png)](previews/Lua.png) | [![Skins tab with searchable lists and a sample inventory](previews/Skins.png)](previews/Skins.png) |

<details>
<summary>Four more views from Rage and Visuals</summary>

| Rage · Anti-aim | Visuals · Local |
| --- | --- |
| [![Rage Anti-aim page](previews/Anti-aim.png)](previews/Anti-aim.png) | [![Visuals Local page](previews/Local.png)](previews/Local.png) |
| **Visuals · Team** | **Visuals · World** |
| [![Visuals Team page](previews/Team.png)](previews/Team.png) | [![Visuals World page](previews/World.png)](previews/World.png) |

</details>

## Build and run

Use 64-bit Windows with Visual Studio 2022 or its Build Tools, the **Desktop development with C++** workload and a Windows SDK. The repository includes Dear ImGui, the fonts and the icon. Once the compiler and SDK are installed, the build works offline.

Download and extract the source or clone this repository. Open PowerShell in the folder containing `build.cmd` and run

```powershell
.\build.cmd
.\build\Fatality.exe
```

You can also double-click `build\Fatality.exe` after building. The window displays **Opening Fatality menu** while Direct3D starts. Use **Alt+F4** or the bottom-right information icon → **Exit** to close it.

## Controls

| Action | How to try it |
| --- | --- |
| Move the window | Drag the wordmark or an empty area. |
| Change the theme or scale | Open **Misc → Menu**. The avatar also switches between the purple and dark themes. |
| Find a setting | Press **Ctrl+F**, type a name and select a result to jump to its tab. |
| Edit a setting | Click a gear for more options. Right-click a label to assign a key while the app has focus. |
| Edit a color | Click a swatch to open the picker or right-click it to copy and paste colors. |
| Save or load a profile | Press **Ctrl+S** to save or **Ctrl+O** to manage profiles. The first save uses the name **Default**. |
| Preview changes | Open **Visuals → Enemy** or **Team** and toggle **Name**, **Box** or **Health** around the mascot. |

Profiles stay in the `profiles` folder beside the executable. The sample inventory and Lua settings last for the current session. **Reload** in Skins restores the sample inventory.

## Tests

Run the interaction tests from the repository root with `.\build.cmd test`. They simulate mouse and keyboard input, check profile round trips, and exercise the inventory and mock script controls. Test profiles are written under the build folder.

To check a real desktop launch, run the following in PowerShell. The window closes itself after ten visible frames. A successful test returns exit code 0.

```powershell
.\build\Fatality.exe --window-test | Out-Null
$LASTEXITCODE
```

To render the Visuals → Enemy page as a PNG without opening a window, run

```powershell
.\build\Fatality.exe --capture "$PWD\enemy.png" 2 1 | Out-Null
```

The first number selects a tab from 0 (Rage) through 5 (Skins) in the order shown above. The second selects the subpage. Rage uses 0 for Aimbot and 1 for Anti-aim. Visuals uses 0 for Local, 1 for Enemy, 2 for Team and 3 for World.

## Source guide

- [main.cpp](src/main.cpp) creates the Win32 window, initializes Direct3D, handles scaling and draws each frame.
- [menu.cpp](src/menu.cpp) manages navigation, search, keybinds and profile files. [pages.cpp](src/pages.cpp) defines the settings panels.
- [ui.cpp](src/ui.cpp), [icons.cpp](src/icons.cpp) and [mascot.cpp](src/mascot.cpp) draw the custom controls and illustrations.
- [skins.cpp](src/skins.cpp) and [lua.cpp](src/lua.cpp) implement the two interactive sample catalogs.

## Credits and fidelity

This is an independent UI recreation. The Legit and Lua layouts, some popup contents and the typeface are approximations based on incomplete references.

- [Dear ImGui v1.91.9b](https://github.com/ocornut/imgui/tree/f5befd2d29e66809cd1110a152e375a7f1981f06) · [MIT license](vendor/imgui/LICENSE.txt)
- [Metropolis by Chris Simpson](https://github.com/dw5/Metropolis/tree/85fa62524e9eb40047bbf64830022e59a02cbaed) · [Unlicense](assets/UNLICENSE)
