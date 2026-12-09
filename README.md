# Jide 0.6.0

Jide is an offline Geometry Dash editor decoration tool for Geode.

## First launch

1. A short JIDE HELLO animation appears once.
2. A Quick Start guide follows the animation.
3. Open a level in the editor and select the structure you want to decorate.
4. Tap the floating J button to open Decoration Studio.
5. Enter one of the supplied JIDE activation keys once to unlock the studio on this device.

## Decoration workflow

1. Select the gameplay blocks or structure to use as the decoration bounds.
2. Open JIDE using the floating editor button.
3. Browse the ten styles. The preview changes to show the selected style's visual grammar.
4. Press BUILD DECORATION to place the composition around the selection.
5. Use the normal GD Undo command to revert the generated objects.

The generator uses named Geometry Dash decoration object IDs and style-specific compositions rather than placing arbitrary blocks. It runs offline.

## Activation

The mod accepts the 250 keys distributed in `JIDE_KEYS.txt`. Key checking is local and offline. This is a lightweight access gate, not server-side licensing or tamper-proof security; keys embedded in a client mod can be extracted.

## Styles

COSMOS, VOIDLINE, CIRCUIT, FRACTURE, AURORA, GLACIER, AQUAMARINE, EMBER, MONOLITH and HALO.

## Build targets

GitHub Actions builds Android32, Android64 and Windows64 packages.

## Verification

A successful CI build confirms compilation and packaging only. It does not prove that the decoration layout looks correct in-game; each target still needs an in-game test.
