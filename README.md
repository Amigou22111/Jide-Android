# Jide 0.7.0

Jide is an offline Geometry Dash editor assistant built for Geode.

## First launch
1. JIDE shows a short HELLO animation once.
2. A Quick Start guide follows the animation.
3. Open a level, select the structure, and open the floating J button.
4. Enter one of the supplied keys in the access panel.

## Decoration workflow
1. Select the blocks / structure to use as the design footprint.
2. Open JIDE and browse the ten visual families.
3. The live preview panel redraws the style sample.
4. Press PREVIEW DECOR to spawn a temporary composition.
5. CANCEL removes the temporary objects; APPLY keeps the generated objects in the level.

## Generation controls
- Ambience toggles the small atmosphere accents.
- Palette cycles four color sets.
- Camera toggles native 2.2 Zoom / Offset camera trigger placement.
- Water FX toggles waterline objects, bubbles, and a native Shock Wave shader trigger.
- Generated decorative objects are assigned to editor layers according to their role.

## Important limits
- Camera placement is currently based on the selected structure's bounds, not on audio analysis.
- Automatic beat detection and music-synchronized camera placement are not implemented.
- Water FX creates water-themed scene dressing and a Shock Wave cue. It does not create a full-screen underwater post-processing shader or change player physics.
- The generated defaults are editable in the Geometry Dash editor.

## Activation
The mod accepts the 250 keys distributed in `JIDE_KEYS.txt`. Key checking is local and offline. This is a lightweight access gate, not server-side licensing or tamper-proof security; keys embedded in a client mod can be extracted.

## Styles
COSMOS, VOIDLINE, CIRCUIT, FRACTURE, AURORA, GLACIER, AQUAMARINE, EMBER, MONOLITH and HALO.

## Build targets
GitHub Actions builds Android32, Android64 and Windows64 packages.

## Verification
A successful CI build confirms compilation and packaging only. It does not prove that the decoration looks correct or that all generated triggers behave as intended in-game. Runtime testing in Geometry Dash is still required.
