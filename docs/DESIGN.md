# Rockz: design notes

Rockz is a GreasyCratez insert effect, modelled on the upright two-footswitch rock pedal. uid `Rckz`, slug `rockz`,
BENT **REV GC-79** (tolex mask, amp-and-record mascot). Started 2026-12-13. Not heard on hardware.

## Sources (numbers and behaviour only; no text, artwork or code copied)

- The maker's manual: distortion first, boost after it; left footswitch is the boost, right footswitch is the
  distortion. Starting points about Boost 11:00, Volume 9:00, Tone 2:00, Drive 1:00. No schematic in the sheet.
- Published clone notes: three cascaded MOSFET stages, a bright cap, a treble blend, then a fourth stage as the
  boost. Topology only. We do not use those brand or model names on the skin or in the programs.
- The bright Vertical face (`briefs/Rockz-ref/photo_front.jpg`, `photo_angle.jpg`): mint enclosure, dark grille,
  gold trim, script labels, two chrome footswitches, a green jewel and a red jewel. The earliest hand-painted units
  were yellow and each one was unique. The teal vertical is the vivid printed face that stands upright, and it is
  the one that fits vertical Q-Links.
- Tone3000, searched 2026-12-13: static captures of this pedal exist (drive settings, boost off on the hardware
  packs; one pack is a circuit sim with the boost on). They were **not** downloaded. A static capture cannot be the
  whole pedal (two footswitches, a tone stack, a speaker choice). The DSP is behavioural.

Everything numeric below is **our reading**, voiced for the bright end: default Speaker is Bright, default Tone is
about 2:00.

## The model (src/rock_engine.h)

```
in -> Input trim
   -> if Rock is on:
        tight high-pass -> three asymmetric soft-clip stages at 2x (47-tap half-band, 23-sample latency)
        -> treble blend (dark low-pass, an opening mid, a presence shelf) -> safety low-pass
        -> speaker (Off / Bright open / Closed) -> Volume
      else: the trimmed input, no latency
   -> if Boost is on: clean gain, a little grit near the top
   -> Mix with a latency-matched dry when Rock is on
   -> both switches off crossfades to the raw input (true bypass)
```

- A bare DI of a dimed non-master-volume amp is fizzy on an MPC, so Speaker defaults to Bright and is labelled ours.
- The real pedal's boost can be extreme. Here it tops out around +16 dB with a little grit, so program 0 stays near
  unity. That is an MPC reading, not the full hardware range.
- Volume's default is lower than the sheet's 9:00 for the same reason.
- Bend off is bit-identical. No latency is reported to the host.
- The two channels match, so a centred input stays centred.

## Measured (tests/dsp_test.cpp, 2026-12-13)

- Init about +0.8 dB against a decaying pluck, peak about 0.28, left equals right.
- Programs inside about -5 .. +4 dB. Clean boost is essentially free of new harmonics; the driven path is not.
- Tone on a chirp: the bright side has more high-frequency energy than the dark side.
- Both switches off matches the raw input after the crossfade.
- CPU about 1.5 % of one PC core at 48 kHz. The MPC's figure is not measured.

## Face (3D redo 2026-12-14, version 0.2.0, skin only)

History: 0.1.0 was a flat striped grille (the user called it "hideous", 2026-12-14); 0.1.1 redrew it flat from the photo.
0.2.0 follows the 3D route of Junkz 0.2.0 and Howlz 0.2.0 (handbook `references/pedal-3d-process.md`; the user loved the
Junkz result and asked for the same here). Skin only: `Q-Links.json`, the BENT page and `src/` are byte-identical to 0.1.1.

Files (all in `tools/`): `face_geom.py` (positions, measured off `briefs/Rockz-ref/photo_front.jpg`, 0.4331 face units
per photo pixel), `face_paint.py` (the flat print, 340 x 640 face units at 5 px per unit, fixed seeds, no font for the
name), `render_pedal.py` (Blender 5.1, path-traced 1280 x 628 plate), `chassis/` (checked in: `face.png`, `pedal.png`,
`anchors.json`), `make_skin.py` (live parts and the deck; needs only Pillow and numpy). Rebuild the plate with
`python tools/face_paint.py` then `blender -b -P tools/render_pedal.py` (`-- --draft` to look); `build_all.py` never
calls Blender.

**The spin, one sentence:** the speakers behind the cloth are records (groove sheen, track gaps, a brass label and a
spindle hole seen through the weave, one per cabinet). The Greasy.wtf mark stands on the strip where the maker's block
letters stand; the name is our own script, drawn as pen strokes in code.

| Part | The photo | Ours (0.2.0) |
|---|---|---|
| Enclosure | mint satin enamel, portrait, die-cast | a modelled box 2.5 x 4.7 x 1.45 in, rolled edges, the same mint, satin with a clear coat; chrome jack nuts on both sides |
| Print | cabinet, head, cabinet in black tolex on the mint; gold piping; handle and feet | the same three blocks, strap handle and rubber feet between them, projected straight down onto the box |
| Cloth | basket weave, pairs of pale threads in a brick pattern | drawn thread by thread, a record seen through it |
| Knobs | four glossy black fluted knobs, white line pointer | real geometry: nine soft flutes, domed top, 0.44 in tall, rendered; the white pointer is a live film strip laid in the cap's own perspective |
| Footswitches | warm chrome on hex nuts, a black button in a chrome collar | washer, hex nut, bushing, collar and a black button, warm nickel; a transparent live button over each |
| LEDs | a green and a red jewel just above the lower cabinet | the same places; live 2D jewels with the family glow (`led_glow.py`) |
| Labels | white hand script, the two Boost labels in a white bubble | Sedgwick Ave (OFL), same bubbles; the top pair under their knobs, the lower pair above theirs, as on the pedal |
| Maker's mark | white block letters at the bottom | the Greasy.wtf mark in white |

The CONTROL DECK (ours) holds the same ten controls as three Q-Link columns on brass plates: Boost (Boost, Tone, Boost
On), Rock (Volume, Drive, Rock On), OURS (Input, Tight, Speaker, Mix), then a set list of five starting points. The
two footswitch keys show the state in a lit window (green Boost, red Rock). The pedal's knobs, jewels and footswitches
duplicate the deck's controls for the same parameters (Goldz, Swellz and Junkz do the same).

What still differs, and why:

- **A 3D view, not a straight-down photo.** That is the point of this route; the camera is 21 degrees off vertical so
  the right wall shows.
- **Small standing parts hide print.** The knobs stand 0.44 in tall, so the lower Tone and Drive labels sit just above
  their knobs and the top labels just under theirs (checked on the draft before polishing).
- **The cloth is brighter than ever but still a little under the photo's** so the labels read.
- **The footswitch is not pushed down when engaged** (the jewel and the deck key show the state), as in Junkz.
- **Values live only on the deck** (the MPC draws live values; the pedal's picture has no windows).

Not seen on the MPC screen (2026-12-14). Skin size about 2.5 MB, the same order as before.

## What this is not

Not a component-level copy and not a Tone3000 profile. Not a licensed amp model. Not heard on an MPC yet.
