# Jide 1.0.0

Jide is an offline Geometry Dash editor extension built for Geode.

## Studio interface
- Animated open/close panel and style transitions.
- Floating J control can be dragged; its position is saved.
- Three functional pages: Decor, Camera, Effects.
- Live style preview and twelve built-in visual families, including Antarctic, Annihilated and Nine Circles.
- Preview / Cancel / Apply workflow for generated objects.
- Floating J control drag uses the Geode touch dispatcher and remembers its editor position.

## Decoration
1. Select the structure in the editor.
2. Open Jide with the floating J control.
3. Choose a style and configure ambience / palette.
4. Press **Preview Decor** to create a temporary draft.
5. Press **Cancel** to remove the draft and restore the original selection, or **Apply** to keep it.

## Camera and effects
- Camera page toggles native camera Zoom / Offset cues around the selected structure.
- Effects page toggles water-themed tiles, bubbles and a Shock Wave shader trigger.
- Generation is based on selected geometry. Automatic music beat detection and beat-synchronized camera choreography are not included in this release.
- Water effects are scene dressing and a shader cue, not a full-screen underwater post-processing system or physics change.

## Activation
The mod supports the 250 keys in `JIDE_KEYS.txt`. Validation is local/offline. This is not server-side licensing and keys embedded in a client binary are extractable.

## Platforms
GitHub Actions targets Android32, Android64 and Windows64.

## Verification
CI success confirms compilation and packaging. It does not replace in-game testing. Check preview creation, cancel rollback, undo behavior and trigger behavior in Geometry Dash before publishing levels.
