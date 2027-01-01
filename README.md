# Rockz

![Rockz](docs/screenshots/rockz.png)

A bright amp-in-a-box plus a clean boost for Akai MPC standalones. The drive is three cascading stages with an open
treble stack, then a speaker filter that defaults to a bright open cab. The boost comes after the drive. Two
footswitches: **Boost** on the left, **Rock** on the right. Modelled on that two-switch rock pedal (a GreasyCratez
recreation: our own code, no brand, logo or text of the original anywhere in the plugin). Plus Tight, a speaker
choice, Mix, and a circuit-bent BENT page.

- uid `Rckz`, version 0.2.3, effect (stereo in / stereo out), BENT rev GC-79 (tolex mask, a small amp whose speaker is a record).
- Needs MPC OS 3.10.1 or later, with External plugins enabled on the MPC (Preferences > Enhancements (Beta) > Enable
  Enhancements and External Plugin Support).
- Also runs on the **MPC Sample** as Knob FX (firmware v1.4.0 or later; MIDI Config > Dev Enhancements (Beta), then
  Custom Plug-In Support), installed from the MPC Sample's microSD card in SD Card Access mode.
- It does not run as an instrument. This is an effect.

## Install

Copy the folder `GreasyCratez - VST - Rockz` (from `build/` after building, or from the release zip) into a folder
named `VST2 Plugins` at the top of a drive the MPC can see, then load **Rockz** as an insert effect.

## Controls

The pedal face (o'clock, 7:00 = fully left, 5:00 = fully right). The sheet's starting point is Boost about 11:00,
Volume about 9:00, Tone about 2:00, Drive about 1:00. Volume here is a little lower than 9:00 so the default sits
near unity.

| Control | What it does |
|---|---|
| **Boost** | Clean gain after the drive, with a little grit at the top of the knob. |
| **Vol** | The drive's output level. The host may nudge this on load. |
| **Tone** | Opens the treble stack. About 2:00 is the bright start. |
| **Drive** | The three gain stages. |
| **Boost On** | The left footswitch and the green jewel. |
| **Rock** | The right footswitch and the red jewel. Off, you hear the boost only (or the dry input if both are off). |

Ours, on the outboard column:

| Control | What it does |
|---|---|
| **Input** | Trim into the circuit, -24 .. +12 dB. |
| **Tight** | A high-pass in front of the drive, for bass. |
| **Speaker** | Off, Bright (open cab, the default) or Closed. |
| **Mix** | Dry blend. |

## Look

The PEDAL page is a 3D picture of the pedal: a path-traced model (our own, made in Blender, checked in as
`tools/chassis/`) of a mint die-cast box with four tall glossy black fluted knobs, two chrome footswitches on hex nuts
and a little amp stack printed on top. A cabinet with basket-weave cloth sits under the knobs, an amp head in black tolex
carries the name in our own script and a brass control strip, and a second cabinet sits under the footswitches. The
speakers behind the cloth are records, and the Greasy.wtf mark stands on the strip at the foot. The four white knob
pointers, the green Boost and red Rock jewels and both footswitches are live on the picture.

To the right is the control deck: the same controls as three Q-Link columns on brass plates (Boost, Rock, and our four
extras: Input, Tight, Speaker, Mix), each with its name and live value, and a set list with five starting points.
0.2.0 is a redraw of this page only (skin only: no sound, parameter or Q-Link change).

## Pages and Q-Links

Two pages: **PEDAL** and **BENT**. Q-Links are vertical columns, top to bottom.

| Column | PEDAL | BENT |
|---|---|---|
| 1 | Boost, Tone, Boost On | Sag, Bias, Bright, Scoop |
| 2 | Vol, Drive, Rock | Gate, Nfb, Voice, Bend |
| 3 | - | - |
| 4 | Input, Tight, Speaker, Mix | - |

Program Mode: Boost, Tone, Drive, Tight; then Vol, Input, Speaker, Mix; then Boost On, Rock.

## Programs (15)

Init is both switches on, Tone on the bright side, Speaker Bright. Bright Stack, Solo, Edge, Chime and Loud Clean
are on the set list. Loud Clean is the boost with the drive bypassed. The bent programs starve the rails, add presence,
swap the clip voice, or scoop the mids.

## MPC Sample (Knob FX)

Six knobs: Drive, Tone, Mix, and with Shift: Boost, Tight, Speaker. Program 0 is an engaged pedal (both switches on).
Volume is not on a Sample knob.

## Status

0.2.3 (2027-01-01): the PEDAL page lies on a butcher-block wood desk. Skin only. Tested on the MPC Key 61.

0.2.2 (2026-12-21): internal rename of two local variables to clear compiler warnings. No change to sound, parameters or Q-Links. 0.2.2 itself has not been on an MPC; 0.2.1 was tested on the MPC Key 61.

0.2.1 (2026-12-16): BENT Scoop now cuts a real 300 Hz to 1.8 kHz mid band (it was dead), and the start-up DC thump is gone (DC blocker primed on load). Built and tested offline; tested on an MPC Key 61 (MPC OS 3.11.0.12) on 2026-12-17.

0.2.0 (2026-12-14): the PEDAL page redone as a Blender-rendered 3D pedal with a control deck, after the Junkz and Howlz
route (handbook `pedal-3d-process.md`). Skin only: `Q-Links.json`, the BENT page and `src/` are byte-identical to 0.1.1.
Built and tested offline (validator 0 errors, 0 warnings, host_sim PASS, desktop snapshot). Tested on an MPC Key 61
(MPC OS 3.10.1.12) on 2026-12-14.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez) and [mpcplug.com](https://mpcplug.com).
The plugins are free. [Leave a tip](https://ko-fi.com/greazy).

## Licence

MIT licence. Copyright (c) 2026 GreasyCratez. All DSP is original; no third-party code. Fonts used for the skin art: Barlow,
Bangers, Jura and Sedgwick Ave (SIL Open Font License; licences in tools/fonts). The Greasy.wtf mark is ours.

## Changes

* **0.2.3** (2027-01-01): the PEDAL page lies on a butcher-block wood desk, with the pedal a little smaller. Skin only: sound, parameters and Q-Links unchanged.
* **0.2.2** (2026-12-21): compiler-warning rename of two local variables in the engine and its test. Sound, parameters and Q-Links unchanged. 0.2.2 only differs from 0.2.1 (tested on the MPC Key 61) by that rename.
* **0.2.1** (2026-12-16): BENT Scoop now cuts a real 300 Hz to 1.8 kHz mid band, and the start-up DC thump is gone. Sound otherwise unchanged. Tested on an MPC Key 61 (MPC OS 3.11.0.12) on 2026-12-17.
* **0.2.0** (2026-12-14): first public release. The PEDAL page is a Blender-rendered 3D pedal with a control deck. No sound change from 0.1.1.
