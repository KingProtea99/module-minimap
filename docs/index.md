# Minimap

A view-only minimap: turns world positions into places on a small round or square map widget, with a map that stays north-up or turns with the player, markers that stick to the edge when they are out of range, and an optional picture of the level behind them. Nothing here is simulation state.

- Version 0.2.0, engine 0.9, no required modules
- View: `view/Minimap.h` (`Setup`, `Mark`, `Backdrop`, `place`, `project`, `northOffset`, `backdrop`)
- UI: `modules/minimap/ui/minimap.ui`

## In the editor

[Modules] > minimap > **Demo**, once the project's game code is built. The world on the left, the minimap made from it on the right: range, turning with the player, the round or square edge. The window ends with the code a game needs for it.

![The minimap demo](images/demo.png)

## Designer surface

View only, so there is no registered system. A programmer fills the markers; designers change the look.

| | |
|---|---|
| Numbers | `Setup`: map size, world range to the edge, rotate, circle or square, edge markers, margin (view values, in your view's tuning) |
| Scene objects | none |
| UI bindings | list `marks` of `minimap::Mark` (offset, shown, at edge, opacity, color) for `minimap.ui` |
| Look | `minimap.ui`: map frame, marker shape and size, the dot for the player |

## Adding

```
tools\module.ps1 add -Project <your project> minimap
```

Put a `Setup` in your view tuning (`view.tuning`) so the numbers can be edited, a list of `Mark` in your HUD view model, and fill the list each frame:

```cpp
// source/view/Hud.h
#include "minimap/view/Minimap.h"
MEALKIT_VIEWMODEL(HudVm) {
    ...
    MEALKIT_LIST(minimap::Mark, marks, 32, "Minimap marks")
};
// source/view/ViewTuning.h
MEALKIT_FIELD(minimap::Setup, minimap, {}, "Minimap");
```

```cpp
// source/view/Hud.cpp, every frame: the focus is the player, the markers are whatever you want to show
const mealkit::Vec2 focus{me.pos.x, me.pos.z};
vm.marksCount = 0;
for (const Pawn& p : state.pawns) {
    minimap::Mark& m = vm.marks[vm.marksCount];
    m.color = p.team == me.team ? kGreen : kRed;
    minimap::place(view.minimap, focus, me.heading, {p.pos.x, p.pos.z}, m);
    ++vm.marksCount; // a hidden marker has m.shown == false and is not drawn
}
```

```
# assets/ui/hud.ui
use map modules/minimap/ui/minimap.ui
  pos 24 24
end
```

## Coordinates

Positions are `(x, z)` seen from above. With `rotate` off, the top of the map is +z and +x is to the right. With `rotate` on, the top of the map is where `heading` points; heading is the angle in radians from +z towards +x (a pawn facing +z has 0, facing +x has pi/2). If your world is oriented differently, swap or negate the components when you pass them in.

## A picture of the level

For a north-up map, render or paint the level from above, put the picture in your copy of `minimap.ui` as the first child of `map`, and bind it:

```
frame level
  size 512 512
  constraints center center
  fill #FFFFFF
  offsetField backdropX backdropY
  scaleField backdropScale
end
```

```cpp
// Level covers 400 x 400 world units around (0, 0); the picture is 512 logical units wide
minimap::Backdrop b;
minimap::backdrop(view.minimap, focus, {0, 0}, {400, 400}, {512, 512}, b);
vm.backdropX = b.offsetX; vm.backdropY = b.offsetY; vm.backdropScale = b.scale;
```

UI nodes cannot rotate by a bound value, so a rotating map shows markers only. For the direction, put an "N" text in your copy with `offsetField northX northY` and fill it from `minimap::northOffset(setup, heading, radius)`.

## Reference

| Function | What it does |
|---|---|
| `place(setup, focus, heading, world, mark)` | Fills a marker: offset, shown, at edge, dimmer at the edge. False when hidden |
| `project(setup, focus, heading, world)` | Offset from the map center, not clamped |
| `northOffset(setup, heading, radius)` | Where an "N" goes on the ring |
| `backdrop(setup, focus, levelCenter, levelSize, imageSize, out)` | Offset and scale of a level picture |
| `pixelsPerUnit(setup)` | Logical units per world unit |

## How it works

It is arithmetic on positions: subtract the focus, turn by the heading when rotating, scale by `mapSize / (2 * range)`, then keep the marker inside the map (shrinking toward the center keeps its direction). It uses `sin`, `cos` and `sqrt`, so it must stay in `view/`: SimCheck rejects them in `sim/`, and results never feed back into the simulation. `Setup` and `Mark` use view fields, so they are outside the content hash.

## Version history

- 0.2.0: demo in the editor (`editor/`)
- 0.1.0: first version (`Setup`, `Mark`, `place`, `project`, `northOffset`, `backdrop`, `minimap.ui`)
