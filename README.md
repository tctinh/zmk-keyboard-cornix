# Cornix keyboard, with layers, cats and a screen dongle

Your letters never move. Your thumbs choose the rest.

This is ZMK firmware for the Cornix split keyboard, used with a USB and Bluetooth dongle that has a small screen. It's a fork of [hitsmaxft/zmk-keyboard-cornix](https://github.com/hitsmaxft/zmk-keyboard-cornix) with its own keymap, shortcuts for Mac, Windows and Linux, a cat for every layer, and status lights.

Download [the interactive guide](guide.html) and open it in a browser to explore the layers and tap each key.

[Layers](#the-layers) · [Cheatsheet](#cheatsheet) · [Design](#why-its-laid-out-this-way) · [Numbers](#tap-for-the-key-hold-for-its-symbol) · [Mouse](#left-hand-moves-right-hand-clicks) · [Mac, Windows, Linux](#same-key-right-shortcut-on-every-computer) · [Bluetooth](#three-bluetooth-computers-and-one-on-usb) · [Screen](#the-cat-tells-you-what-the-keyboard-is-doing) · [Helper](#with-and-without-the-helper-program) · [Lights](#the-lights-warn-you-about-hidden-states) · [Flashing](#put-new-firmware-on-it) · [Problems](#when-something-is-wrong) · [Building](#board-and-build-notes)

![Cornix with dongle](images/cornix_with_dongle.png)

## The layers

In the pictures, lighter keys do the same as on BASE, or nothing if they're empty.

### BASE

![BASE layer](images/layers/base.svg)

- **Left knob:** turn for the next or previous tab, press for the next input language.
- **Right knob:** turn to scroll, press for mouse mode.
- **↑** held is right Shift. Tap, then hold, to keep going up.
- **Win** tapped twice opens a terminal on KDE.

### NUM

![NUM layer](images/layers/num.svg)

Tap a key for the big label, hold it for the small one.

### FUNC

![FUNC layer](images/layers/func.svg)

- **Left knob:** turn for undo or redo.
- **Right knob:** turn for volume, press for mute.

### SYS

![SYS layer](images/layers/sys.svg)

- **Left knob:** turn to zoom.
- **Right knob:** turn to choose Mac, Windows or Linux.
- **Auto shift** (`H`): hold a letter for its capital. Press SYS + `H` again to turn it off.

### MOUSE

![MOUSE layer](images/layers/mouse.svg)

## Cheatsheet

### Keys that do more than one thing

| Key | Hold | Tap | Tap twice |
|---|---|---|---|
| FUNC | FUNC layer | FUNC for one key | – |
| NUM, left or right | NUM layer | number mode | – |
| Right Space | NUM layer | Space | – |
| MOUSE | MOUSE layer | leaves mouse mode | mouse mode stays on |
| Win | Win | app menu (Windows, KDE) | terminal (KDE) |
| ↑ | right Shift | up | second press held: keeps going up |
| Numbers and symbols on NUM | its Shift symbol | the plain key | – |
| Letters, with auto shift on | the capital | the letter | – |
| Tab, Shift, Ctrl on SYS | 1 second: Bluetooth 1, 2, 3 | Tab, Shift, Ctrl | – |

### Knobs

| Layer | Turn left knob | Press left knob | Turn right knob | Press right knob |
|---|---|---|---|---|
| BASE | change tab | next language | scroll | mouse mode |
| NUM | change tab | back to BASE | scroll | mouse mode |
| FUNC | undo, redo | back to BASE | volume | mute |
| SYS | zoom | back to BASE | Mac, Windows, Linux | mouse mode |
| MOUSE | change tab | next language | scroll | leave mouse mode |

### Combos: press two keys together

| Press | Does | Use it when |
|---|---|---|
| X + C | Copy | Anywhere except a terminal, where Ctrl+C stops the program |
| C + V | Paste | Editors, browsers, chat |
| V + B | New line (Shift+Enter) | Chat and AI prompts, without sending |
| Esc + Q | Close tab | Browser and editor tabs |
| Tab + A | Switch window | Keep A held and tap Tab to go further |
| \\ + ↑ | ' | Writing don't and it's |
| J + K | Left click | With a trackball, hands on the letters |
| K + L | Right click | The same |
| Both Spaces | Mouse mode on or off | Press them at almost the same moment |

### One-shot: press together, let go, then the key

They wait 2 seconds for the next key. Keep holding FUNC + left NUM to use several SYS commands in a row. Use **left** NUM.

| Press together | Then | Example |
|---|---|---|
| Two of Ctrl, Win, Alt, left Shift | any key | Ctrl+Shift, then T: reopen a closed tab |
| NUM + one or two modifiers | a number or symbol | Win+NUM, then 3: Win+3. Hold the 3 for Win+Shift+3 |
| FUNC + one or two modifiers | a FUNC key | Shift+FUNC, then H: select to the start of the line |
| FUNC + NUM | one SYS key | FUNC+NUM, then F: open files |
| FUNC + NUM + Shift | ← or → | Take the window to the next workspace (KDE) |
| FUNC, once | one FUNC key | FUNC, then T: F5 |

### Everything it supports

| Feature | How |
|---|---|
| [Number mode](#tap-for-the-key-hold-for-its-symbol) | tap NUM. It turns itself off when the number is done |
| [Auto shift](#tap-for-the-key-hold-for-its-symbol) | SYS + H. Hold a letter for its capital |
| [Mouse mode](#left-hand-moves-right-hand-clicks) | right knob, or both Spaces |
| [Shortcuts for Mac, Windows and Linux](#same-key-right-shortcut-on-every-computer) | found by itself on USB, or SYS + right knob |
| [Three Bluetooth computers and USB](#three-bluetooth-computers-and-one-on-usb) | SYS, hold Tab, Shift, Ctrl or \\ |
| [Apps, files and workspaces](#same-key-right-shortcut-on-every-computer) | SYS + left hand |
| [Screenshots, lock, rename, task manager](#same-key-right-shortcut-on-every-computer) | FUNC + S, \\, L, N, M |
| Music, volume, brightness | FUNC + arrows, FUNC + right knob, FUNC + comma and period |
| [A cat for every layer](#the-cat-tells-you-what-the-keyboard-is-doing) | on the dongle |
| [Language hat and temperature](#with-and-without-the-helper-program) | needs the helper program |
| [Battery of both halves](#the-cat-tells-you-what-the-keyboard-is-doing) | top right of the screen |
| [Warning lights](#the-lights-warn-you-about-hidden-states) | on both halves |

## Why it's laid out this way

| Layer | Question | How to get there |
|---|---|---|
| **BASE** | What am I writing? | Always on |
| **NUM** | Which number or symbol? | Hold either `NUM` or right `Space`. Tap either `NUM` for number mode |
| **FUNC** | What should happen? | Hold left `FUNC`. Tap it once for one key only |
| **SYS** | Where do I go? | Hold `FUNC` and left `NUM` together. Press both and let go for one key only |
| **MOUSE** | What do I point at? | Hold right `MOUSE`, or press the right knob to keep it on |

- **Letters never move.** Left Space is always Space, and holding a letter does nothing special unless you turn on auto shift.
- **One layer, one question.** If you know what you want, you know which thumb to press.
- **Layers only add what BASE is missing.** Modifiers stay where they are on every layer. A combo is a second, faster way to do something.
- **Left hand does, right hand moves.** Undo, cut, close and open are on the left. Home, pages, lock and music are on the right.
- **The keycaps are right.** Symbols sit where the Cornix prints them: ; on F, - on G, = on H.
- **A key is an idea, not a shortcut.** "Lock" is one key, and the dongle knows how each system does it, with its default settings.
- **Modes are easy to see and easy to leave.** Number mode ends itself, mouse mode has its own cat and a green light, and auto shift puts a frame around the Shift symbol.
- **Dangerous keys are slow.** Bluetooth and flashing need a full second.

## Tap for the key, hold for its symbol

On NUM, hold a digit or punctuation key for a quarter of a second to type its shifted symbol. Backspace works normally. Hold either Shift and press Backspace to delete forward.

| Keys on NUM | Tap | Hold |
|---|---|---|
| Q to P | `1 2 3 4 5 6 7 8 9 0` | `! @ # $ % ^ & * ( )` |
| F G H J | `; - = '` | `: _ + "` |
| K L | `[ ]` | `{ }` |
| Esc | `` ` `` | `~` |
| Bksp | Backspace | repeat Backspace |

### Number mode

Tap either `NUM` once and type. It turns itself off:

- after 1.5 seconds, if you type nothing
- 5 seconds after the last digit
- as soon as you type something that isn't part of a number

After a digit, `. , / * + - =` and Backspace keep it on, so you can type `12.5*3=` in one go. Tap `NUM` again to leave early.

### Good to know

- Left `Space` is only ever Space. Right `Space` is Space when tapped and NUM when held.
- Fast typing always counts as tapping, so symbols don't slip in.
- `\`+`↑` gives a quick `'` without leaving BASE.

## Left hand moves, right hand clicks

- **For a moment:** hold right `MOUSE`.
- **To stay:** press the right knob, press both Spaces, or double-tap `MOUSE`.
- **To leave:** the knob or both Spaces again, or tap `MOUSE` once.

| Keys | Do |
|---|---|
| W A S D | Move the pointer |
| J or left Space | Left click |
| K | Right click |
| H | Middle click |
| U, I | Back, forward |
| , and . | Scroll down, scroll up |

Backspace and Enter work as usual.

## Same key, right shortcut on every computer

Each key stands for an idea, such as "lock". The dongle sends that system's own default shortcut.

- **On USB** it recognises the system about a second after you plug in.
- **On Bluetooth** it can't tell, and uses Mac until you choose.
- **To choose:** hold SYS and turn the right knob. The cat's monitor shows MAC, WIN or LINUX. It's remembered for USB and for each Bluetooth computer.

| Idea | Keys | Mac | Windows | Linux (KDE) |
|---|---|---|---|---|
| Copy, paste | X+C, C+V | ⌘C, ⌘V | Ctrl+C, V | Ctrl+C, V |
| Copy, paste in a terminal | FUNC + C, V | ⌘C, ⌘V | Ctrl+Shift+C, V | Ctrl+Shift+C, V |
| Cut, undo | FUNC + X, Z | ⌘X, Z | Ctrl+X, Z | Ctrl+X, Z |
| Next tab | FUNC + A | Ctrl+Tab | Ctrl+Tab | Ctrl+Tab |
| Previous tab | FUNC + D | Ctrl+Shift+Tab | Ctrl+Shift+Tab | Ctrl+Shift+Tab |
| Redo | FUNC + left knob | ⌘Shift+Z | Ctrl+Y | Ctrl+Shift+Z |
| Close tab | FUNC + Esc or Esc+Q | ⌘W | Ctrl+W | Ctrl+W |
| Close window | FUNC + F | ⌘Q (quits) | Alt+F4 | Alt+F4 |
| Line start, end | FUNC + H, G | ⌘←, ⌘→ | Home, End | Home, End |
| Screenshot, area | FUNC + S | ⌘Shift+4 | Win+Shift+S | Win+Shift+PrtSc |
| Screenshot, all | FUNC + \\ | ⌘Shift+3 | PrtSc | PrtSc |
| Lock | FUNC + L | Ctrl+⌘Q | Win+L | Win+L |
| Task manager | FUNC + M | ⌘Option+Esc | Ctrl+Shift+Esc | Win+Esc |
| Rename | FUNC + N | Enter | F2 | F2 |
| Files | SYS + F | ⌘Option+Space | Win+E | Win+E |
| Workspace 1 to 4 | SYS + Q W E R | Ctrl+1 to 4 | none | Win+F1 to F4 |
| Next workspace | SYS + → | Ctrl+→ | Ctrl+Win+→ | Ctrl+Win+→ |
| All windows | SYS + T | Ctrl+↑ | Win+Tab | Win+W |
| Apps 1 to 8 | SYS + A S D G Z X C V | you assign them | Win+1 to 8 | Win+1 to 8 |
| Language | press the left knob | Ctrl+Space | Win+Space | Ctrl+Space |
| Terminal | Win, twice | none | none | Ctrl+Alt+T |

On a Mac, turn on Ctrl+1 to 4 in the keyboard settings for workspaces, and give Ctrl+Option+Shift with A S D G Z X C V to the apps you want. On Windows and KDE the app keys open the first eight taskbar icons, so drag an icon to change its key.

## Three Bluetooth computers and one on USB

All of these are on SYS and need a **1-second hold**, so they can't happen by accident.

| SYS + | Does |
|---|---|
| Tab, Shift, Ctrl | Bluetooth computer 1, 2 or 3. Together with another key they are still Tab, Shift and Ctrl |
| \\ | Switch between USB and Bluetooth |
| Bksp | Forget the Bluetooth computer that is chosen now |
| B, N | Flashing mode: B for the left half, N for the right half |

To add a new computer:

1. Hold SYS + `Tab`, `Shift` or `Ctrl` to choose a free place.
2. On the computer, connect to **Cornix Dongle** in its Bluetooth settings.
3. If it isn't a Mac, hold SYS and turn the right knob to the right system.

## The cat tells you what the keyboard is doing

| | |
|---|---|
| ![Bongo cat](images/cats/base.png)<br>**BASE:** the bongo cat types along with you | ![Cat with a calculator](images/cats/num.png)<br>**NUM:** the calculator shows your sum. A lone symbol becomes a spell |
| ![Wizard cat casting LOCK](images/cats/func.png)<br>**FUNC:** the wizard, with its monocle, casts each command by name. Combos on BASE do this too | ![Cat at a control desk](images/cats/sys.png)<br>**SYS:** the bongo cat wears a headset. Its monitor shows the system, and it pulls the lever when you send a command |
| ![Cat hunting](images/cats/mouse.png)<br>**MOUSE:** the cat hunts the mouse you are moving | ![Cat in a rocket](images/cats/rocket.png)<br>**Moving the cursor:** the rocket flies for arrows, Home, End, PgUp and PgDn |
| ![Cat with paper planes](images/cats/enter.png)<br>**Enter:** one paper plane for each press | ![Letters flying away](images/cats/many.png)<br>**Backspace:** deleted letters fly away, one for each press |

- **Top left:** USB or Bluetooth, and which computer.
- **Thermometer:** the computer's temperature, with the [helper](#with-and-without-the-helper-program).
- **Top right:** battery of each half. Sleepy Zs mean a half is below 20%.
- **Bottom left:** Ctrl, Win, Alt and Shift. A frame around Shift means auto shift is on.
- With a one-shot layer, its cat stays until you press a key or 2 seconds pass.

### Ctrl, Win, Alt and Shift on each system

The symbols at the bottom left change with the system. An underline shows a held or pending modifier, even when a layer is active. For example, tap Win + left NUM together. You should see NUM and an underline under Win until you press a key or two seconds pass. This works without the helper.

| Mac | Windows | Linux |
|---|---|---|
| ![Mac symbols](images/symbols/mac.png)<br>Control, Command, Option, Shift | ![Windows symbols](images/symbols/win.png)<br>Ctrl, Windows, Alt, Shift | ![Linux symbols](images/symbols/linux.png)<br>Ctrl, Super, Alt, Shift |

### With and without the helper program

The helper is a small program on your computer. The dongle can't see these two things by itself: your input language and the temperature.

| Without the helper | With the helper |
|---|---|
| ![Cat without a hat](images/cats/base.png) | ![Cat with a nón lá and a thermometer](images/cats/viet.png) |

| Feature | Without | With |
|---|---|---|
| Language on the screen | no hat in any language | on Mac and Linux, every cat wears a nón lá for Vietnamese |
| Language lights | blue, even for Vietnamese | on Mac and Linux, red for Vietnamese, blue for US |
| Temperature | no thermometer | shown on Linux and Windows, over USB |
| Everything else | works | works the same |

### Install the helper

Windows supports USB temperature only. Language detection works on Mac and Linux.

| System | Run | Language it sees | Temperature |
|---|---|---|---|
| Linux | [`tools/cornix-lang/linux/install.sh`](tools/cornix-lang/linux/install.sh) | fcitx5, ibus, GNOME and KDE layouts | the CPU |
| Windows | [`tools/cornix-lang/windows/install.cmd`](tools/cornix-lang/windows/install.cmd) | Unsupported | Hottest available CPU sensor via LibreHardwareMonitor or OpenHardwareMonitor, otherwise a Windows thermal zone if available |
| Mac | [`tools/cornix-lang/mac/install.sh`](tools/cornix-lang/mac/install.sh) | Apple's Vietnamese input, OpenKey. Not EVKey | no |

The [helper's own page](tools/cornix-lang/README.md) explains how to check it, test the hat and remove it.

## The lights warn you about hidden states

| Light | Half | Means |
|---|---|---|
| 🔴 Red flash | both | Typing Vietnamese on Mac or Linux. Needs the [helper](#with-and-without-the-helper-program) |
| 🔵 Blue flash | both | Typing US English |
| 🟢 Green, every 3 seconds | right | Mouse mode is on, so letters don't type |
| ⚪ White, every 3 seconds | left | Caps Lock is on |
| 🟣 Purple, three blinks | that half | It lost the dongle |

The keyboard has no Caps Lock key, so white only appears if something else turned it on. The lights have no power between flashes, to save the battery.

## Put new firmware on it

1. Open the newest green build on the [Actions page](https://github.com/tctinh/zmk-keyboard-cornix/actions) and download **firmware** at the bottom. Unzip it. GitHub needs you to be signed in for this.
2. **Dongle:** plug it in and press its reset button twice, quickly. A drive appears. Copy `cornix_dongle_nosd.uf2` to it.
3. **Left half:** plug it in by USB and hold SYS + `B` for 1 second. Copy `cornix_left_for_dongle_nosd.uf2`.
4. **Right half:** the same with SYS + `N` and `cornix_right_nosd.uf2`.

The drive disappears by itself when it's done. **Keys, layers and cats only need the dongle.** Only the lights need the halves.

Leave the two files with "reset" in their name alone unless the parts no longer find each other: they erase the saved settings and pairing.

> [!NOTE]
> The newest changes passed simulated tests on a computer, but haven't been tried on a real keyboard yet: recognising the system, one-shot layers, and the green, white and purple lights.

## When something is wrong

| You see | Do this |
|---|---|
| Copy or paste does nothing | The system is probably wrong. Hold SYS and read the monitor, then turn the right knob |
| Letters move the pointer | Mouse mode is on. Press the right knob |
| A held letter becomes a capital | Auto shift is on. Press SYS + H |
| Letters give numbers | Number mode is on. Tap NUM, or wait 1.5 seconds |
| You pressed the wrong one-shot | Wait 2 seconds and it's gone |
| It types on the wrong computer | Hold SYS + \\ for 1 second, or choose with Tab, Shift or Ctrl |
| SYS + Q to R does nothing | Windows has no shortcut for numbered workspaces. Use SYS + ← or →. On KDE, create the workspaces first |
| Screenshot or task manager does nothing on KDE | Install Spectacle and System Monitor |
| Purple light | Check that the dongle has power and is close by |

## Change a key

The layout is in [`config/cornix.keymap`](config/cornix.keymap), with an identical copy in [`boards/jzf/cornix/cornix.keymap`](boards/jzf/cornix/cornix.keymap). Change both, push, and flash the dongle. The shortcuts for each system are in [`src/behavior_os_key.c`](src/behavior_os_key.c). ZMK Studio is turned off, so it can't change the layout.

## Board and build notes

The board definitions come from the original project. These are its parts:

- `cornix_left//zmk`: left half without a dongle
- `cornix_right//zmk`: right half
- `cornix_ph_left//zmk`: left half with a dongle
- `cornix_dongle_adapter`: the dongle's key matrix and Bluetooth role
- `cornix_dongle_eyelash`: screen hardware. Use it only when the dongle board doesn't already have `zephyr,display`
- `cornix_lang_light`: the lights described above
- `cornix_indicator`: the original battery and connection lights, not used here

### Zephyr 4.1

It builds on ZMK `main` with Zephyr 4.1. Always use qualified ZMK board names such as `nice_nano//zmk`. The plain `nice_nano` target may select `CONFIG_SETTINGS_NONE=y`, lose the Bluetooth identity after a restart, and break the pairing between the parts.

For every nice!nano dongle or reset build, the final `.config` must contain these lines, and must not contain `CONFIG_SETTINGS_NONE=y`:

```text
CONFIG_NVS=y
CONFIG_SETTINGS_NVS=y
```

### What gets built

[`build.yaml`](build.yaml) has the full list.

| File | For |
|---|---|
| `cornix_dongle_nosd` | Dongle |
| `cornix_left_for_dongle_nosd` | Left half, with the dongle |
| `cornix_right_nosd` | Right half |
| `cornix_left_default_nosd` | Left half, without a dongle |
| `reset_nicenano_nosd` | Erases the dongle's settings |
| `cornix_reset` | Erases a half's settings |

### Recovery

If the parts no longer find each other, flash the matching reset file to every part whose pairing must be cleared, then flash the normal files again and restart both halves together.

Cornix has used the no-SoftDevice flash layout since v2.3. For older firmware, stock RMK, or a board that no longer enters UF2 mode, follow the [bootloader recovery guide](bootloader/README.md). Don't mix firmware roles or flash layouts without resetting the parts.

### Original project

- [Installation guide](http://gh.bhee.online/zmk-keyboard-cornix/en/), also [in Chinese](http://gh.bhee.online/zmk-keyboard-cornix/zh/)
- The [Chinese](README_zh.md) and [Japanese](README_jp.md) READMEs here describe the original project, not this keymap
- [ZMK documentation](https://zmk.dev/docs/)
- [RMK firmware project](https://rmk.rs/)
