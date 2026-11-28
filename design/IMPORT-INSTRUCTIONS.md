# Bring the design into Figma

Cloud file: https://www.figma.com/design/f2UJdA9gzFloNNxYaVS6xl . The MCP Starter quota blocked edits after file creation; this file is currently blank.

Quick review: drag `front-panel.svg`, `consumer.svg`, `archive.svg` and `dub.svg` onto a Figma Design canvas. These contain editable vector artwork; text may be converted by SVG import.

For real text layers and component assemblies, in Figma Desktop open Plugins → Development → Import plugin from manifest, select this folder's `manifest.json`, then run **REPRINT editable panel import** inside the cloud file. The script creates two pages: four front-panel review frames and seven reusable knob/reel components. It uses an available font (prefers IBM Plex Sans). It does not upload or download external images. Each execution imports a fresh set, so run once per empty file. This local importer has been syntax-checked but could not be executed or visually verified in Figma due to the tool quota.

Native implementation screenshots (`native-*.png`) show the compiled GUI, not Figma exports. Vector designs are a design reference; numeric controls and selectors are fully functional in the native GUI.
