# TTWVR Field Lights

Throwable R-3 road flares for Tale of Two Realities 1.1.8 with ray tracing. Strike a flare with both hands, light your way through a tunnel, or pick up a burning flare and throw it again. Human NPCs can carry and use them too.

**[Download Field Lights for MO2](https://github.com/ethanfel/TTWVR-Field-Lights/releases/download/v1.1.8-r12/TTWVR-Field-Lights.zip)** · [Optional darker interiors](https://github.com/ethanfel/TTWVR-Field-Lights/releases/download/v1.1.8-r12/TTWVR-Field-Lights-Interiors.zip)

## Install

1. Start with a working TTWVR 1.1.8 installation with TTW, YUPTTW, xNVSE and JIP LN. Enable **Ray Tracing** in the VR settings.
2. Install the Field Lights ZIP in MO2 and enable **TTWVR Field Lights** and **TTWVRFieldLights.esp**. When updating, choose **Replace** for your existing entry. MO2 shows **1.1.8.12**.
3. If you want darker ambient light in Jury St. Tunnels and Goodsprings Cave, install and enable the separate Interiors ZIP.

## Use a flare

- Buy capped flares from Moira or Chet, craft three at a workbench, or look in the Jury St. Station maintenance toolbox. Some service-area toolboxes, emergency cabinets and human NPCs also carry them.
- Assign **R-3 Flares** to a TTWVR hotkey with a body holster. Draw with either grip. Grip the cap with your other hand and pull it off to ignite the flare.
- Release your grip to drop or throw it. Grip the burning tube to pick it up again, or point, hold grip and flick to pull it back with TTWVR’s gravity glove. Ignition consumes one flare. Picking it up again continues its burn timer.

## Settings

In `NVSE/Plugins/TTWVRFieldLights.ini`, `FlareMinutes=3` sets the burn time. `NpcMaxLight=35` sets how dark it must be for a human carrying a flare to use it in combat. Under `[Testing]`, `GiveKit=1` grants five capped flares once per save and `Diagnostics=1` writes `TTWVRFieldLights.log` in the game directory.

## Experimental flashlight

On this branch, set `PipBoyTorch=1` and `GiveKit=1` under `[Testing]` to receive the CD-4 in a test profile. Its lens uses the stock Pip-Boy light’s color, brightness and range. The game submits a point light even when the CD-4 requests a 35° cone. The published r12 download contains the flares. [RT comparison](https://github.com/ethanfel/TTWVR-Field-Lights/blob/test/pipboy-torch/tests/pipboy-light.tsv)

## Build from source

Run `make package TTW_DATA="/path/to/TTW masters" TEMPLATE="/path/to/tincan01.nif" ASSET_PYTHON="/path/to/python"` with Blender and the 32-bit MinGW-w64 C++ compiler installed. Use your game's loose tin can mesh as the collision template. The asset Python environment needs PyFFI, Pillow and NumPy. The verified MO2 archives are written to `build/`.
