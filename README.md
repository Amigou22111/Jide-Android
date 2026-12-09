# Jide 0.5.2

Jide is an offline Geometry Dash editor decoration tool for Geode.

## Android editor workflow

1. Open a level in the editor.
2. Select the gameplay blocks or structures to decorate.
3. Tap the floating **J** button.
4. Switch between the ten built-in visual styles.
5. Press **BUILD DECORATION**.

Jide places actual Geometry Dash decoration objects around the selected structure. The generated pieces are colored to match the chosen style, selected after placement, and grouped into one undo action. The generator is deterministic and works offline; it does not require an API key or network connection.

## Built-in styles

COSMOS, VOIDLINE, CIRCUIT, FRACTURE, AURORA, GLACIER, AQUAMARINE, EMBER, MONOLITH and HALO.

## Build targets

GitHub Actions builds Android32, Android64 and Windows64 packages. Android64 is intended for most modern Android devices; Android32 is for devices running a 32-bit Android build.

## Verification note

A successful CI build confirms that the mod compiles and packages for that target. It does not replace an in-game test on a real Geometry Dash installation.
