# Emotes

Gestures and stickers players show each other: wave, cheer, sit, a sparkle pose. You write the list as text; the module keeps who is showing what, the wait between two emotes and which ones are unlocked.

- Version 0.1.1, engine 0.9.74 or later, requires the `sim` engine module
- State: `emotes::Emoter`, one per player
- Code: `sim/Emotes.h` (rules), `sim/EmoteSystem.cpp` (registered system), `view/EmotesView.h` (screens), `editor/Demo.cpp` (demo in the editor)

## Adding

```
tools\module.ps1 add -Project <your project> emotes
```

Copy `modules/emotes/docs/examples/friends.emote` to your project's `assets/emote/` and edit it.

## Writing emotes

```
@format emote 1

emote wave
  title Wave
  sticker Hi!
  seconds 2
  cooldown 1
```

| Line | Meaning |
|---|---|
| `title` | What the list shows: a strings key or the text (default: the name) |
| `sticker` | What the bubble shows (default: the title) |
| `seconds` | How long it lasts. Left out: until stopped |
| `cooldown` | Seconds before this player may play any emote again |
| `locked` | `yes`: has to be unlocked first |

At most 32 emotes. A mistake is reported with its file and line, and there are then no emotes at all.

## Designer surface

With module composition, no code is needed. Put it on `kind Pawn` so each player has their own:

```
kind Pawn
  use emotes
order
  emotes
```

| | Names |
|---|---|
| Events | `played`, `ended`, `unlocked`, `refused` (`from` picks an emote) |
| Actions | `play`, `unlock` (with an emote), `stop` |

**Respawns.** A component on `kind Pawn` belongs to one character: a character that respawns starts over. If your characters can fall or die, have the game declare a `Player` kind and put the system there (`kind Player` in game.compose). That takes a little code: `systems.setup(composition, {"Pawn", "Player"}, ...)`, `systems.place(state.parts, "Player", slot, tick)` for every player at match start and when one joins, and `mealkit::sim::Id<PlayerSlot>{slot, 1}` as the id for `systems.act`.

## From code

```cpp
#include "emotes/sim/EmoteSystem.h"
// in your PlayerSlot
MEALKIT_FIELD(emotes::Emoter, emoter, {}, "Emotes");

emotes::play(slot.emoter, files.book, command.emote); // from the player's confirmed command
emotes::step(slot.emoter);                           // every tick
if (moved) emotes::stop(slot.emoter);
```

## The screens

`assets/ui/emote_wheel.ui` lists the emotes; `emote_bubble.ui` is one speech bubble you place over a character. Fill them with `emotes::fill(vm, emoter, files, ctx.strings)`. The `emotes.play` action's list index is the emote. A button press reaches only this PC: send it to the simulation as a command (`mealkit::sim::sendCommand`) so every player sees it. The screen code takes the engine's strings, so include `mealkit/loc/Strings.h` there.

## Version history

- 0.1.2: the game text in Japanese, Chinese (Simplified and Traditional), Spanish, French, German and Brazilian Portuguese (machine translated)
- 0.1.1: the docs say how to keep what a player has through a respawn, and what the screen code includes
- 0.1.0: first version
