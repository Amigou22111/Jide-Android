# Jide 1.0.0

Jide is a free Geometry Dash editor extension built for Geode.

## Studio
- Animated, draggable floating J control.
- Decor, Camera and Effects pages.
- Twelve visual families, including Antarctic, Annihilated and Nine Circles.
- Six composition blueprints: Frame, Cathedral, Reef, Spire, Fracture and Halo Array.
- Separate density, ambience and palette controls.
- Live style preview and Preview / Cancel / Apply workflow.
- No activation keys, registration gate or key entry screen: all included features are available immediately.

## Decoration
1. Select the structure in the editor.
2. Open Jide with the floating J control.
3. Choose a style, a composition form and configure density / ambience / palette.
4. Press **Preview Decor** to create a temporary draft.
5. Press **Cancel** to remove the draft and restore the original selection, or **Apply** to keep it.

## Camera and effects
- Camera page adds native camera Zoom / Offset cues around the selected structure.
- Effects page adds water-themed tiles, bubbles and a Shock Wave shader trigger.
- Automatic music beat detection and beat-synchronized camera choreography are not included.
- Water effects are scene dressing and a shader cue, not a full-screen underwater post-processing system or physics change.

## Platforms and build artifacts
GitHub Actions builds three separate packages: **Jide-Android32**, **Jide-Android64** and **Jide-Win64**. Download the required platform artifact from the latest successful Actions run. If an artifact is deleted, rerun the workflow by pushing a new commit; the build recreates all three packages.

## Verification
CI success confirms compilation and packaging. It does not replace in-game testing. Check preview creation, cancel rollback, undo behavior and trigger behavior in Geometry Dash before publishing levels.

## Included template assets

The mod package now includes an original six-style composition recipe pack at `resources/templates/jide-template-pack.json` and six matching vector preview plates in `resources/previews/` (Cosmos, Antarctic, Aquamarine, Fracture, Voidline and Nine Circles). These preview plates are design references, not captured screenshots from Geometry Dash. The assets are stored under Geode's `resources/` directory and are included in the mod package by the Geode CMake setup.
