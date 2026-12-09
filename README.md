# Jide 0.7.0

Jide is an offline Geometry Dash editor assistant built for Geode.

## First launch
1. JIDE shows a short HELLO animation once.
2. A Quick Start guide explains the editor workflow.
3. Open a level, select the structure, and open the floating J button.
4. Enter one of the supplied keys in the access panel.

## Decoration workflow
1. Select the blocks / structure to use as the design footprint.
2. Open JIDE and browse the ten visual families.
3. The live preview panel redraws the style sample.
4. Press PREVIEW DECOR to spawn a temporary composition.
5. CANCEL removes the temporary objects; APPLY keeps the generated objects in the level.

## Generated content
- Edge pieces now use matching Geometry Dash outline-top and outline-pillar objects rather than stretching one generic sprite for every edge.
- Style-specific ornaments and optional ambient particles are added around the selected footprint.
- The generator adds native 2.2 camera Zoom and Offset triggers at the section entry / centre / exit.
- A native Shock Wave shader trigger is added as a soft ripple / drop-impact cue. It can be edited in Geometry Dash's Edit Object dialog.
- The camera and shader cues are geometry-based defaults. Automatic beat detection from the level song and automatic music-synced camera placement are not implemented yet.

## Activation
The mod accepts the 250 keys distributed in `JIDE_KEYS.txt`. Key checking is local and offline. This is a lightweight access gate, not server-side licensing or tamper-proof security; keys embedded in a client mod can be extracted.

## Styles
COSMOS, VOIDLINE, CIRCUIT, FRACTURE, AURORA, GLACIER, AQUAMARINE, EMBER, MONOLITH and HALO.

## Build targets
GitHub Actions builds Android32, Android64 and Windows64 packages.

## Verification
A successful CI build confirms compilation and packaging only. It does not prove that the decoration looks correct or that all generated triggers behave as intended in-game. Runtime testing in Geometry Dash is still required.
