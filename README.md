# Margin Editor

An editor for setting and previewing nine-slice margins on Slate brushes.

[Русский](README.ru.md) · [Documentation](https://dontfwiththej.github.io/UE-Margin-Editor/) · [Fab](https://www.fab.com/)

## Contents

[Features](#features) · [Enable the plugin](#enable-the-plugin) · [Edit brush margins](#edit-brush-margins) · [Install a packaged build](#install-a-packaged-build) · [Build from source](#build-from-source) · [License](#license)

## Features

- Adjust four brush margins with guides or numeric fields.
- Preview how a brush scales horizontally, vertically and along both axes before applying changes.

## Enable the plugin

<!-- readme-only:start -->
If the plugin is missing from the list, [install a packaged build](#install-a-packaged-build) or [build it from source](#build-from-source).
<!-- readme-only:end -->

Open **Edit → Plugins**, search for **Margin Editor** and enable it. Restart Unreal Editor if prompted.

![Margin Editor enabled and shown as the only result in Plugins](docs/images/plugin_enabled.png)

## Edit brush margins

### Open Margin Editor

Select a single Slate brush in **Details** and assign its image. Set **Draw As** to **Box** or **Border** to use nine-slice rendering, then click **Edit** next to **Margin**.

![The Edit button beside Margin in the Slate brush properties](docs/images/details_edit_button.png)

In **Box** mode the corners retain their shape, the edges stretch along their length, and the center stretches in both directions. **Border** tiles the edges and leaves the center empty.

### Set and preview the margins

Drag a guide or enter values in **Left**, **Top**, **Right** and **Bottom**. The **Units** menu switches between pixels, normalized values and percentages. **Push Guides** lets a dragged guide move the opposite guide on contact. With it off, the dragged guide stops at the opposite one.

Use the mouse wheel to zoom and right-drag to pan. **Fit** resets the view to fit the image. Under **Appearance**, the **Background**, **Guides** and **Canvas** controls offer presets and custom colors.

Use **Show Preview** if the panel is hidden. The **Horizontal**, **Vertical** and **Both** cards show the three scaling directions, with a separate scale control for each. **Pause** freezes all three previews.

![Margin Editor with the four guides and the three scaling preview cards](docs/images/editor_interface.png)

### Apply changes

**Apply** writes the margins back to the selected brush. **Close window on Apply** controls whether the editor closes at that point. **Cancel** closes it and leaves any unapplied changes out of the brush.

<!-- readme-only:start -->

## Install a packaged build

With Unreal Editor closed, copy the packaged `MarginEditor` folder into one of these locations:

| Scope | Destination |
| --- | --- |
| One project | `<Project>/Plugins/` |
| Projects using the same UE installation | `<UE>/Engine/Plugins/` |

Use a package built for your engine version and platform. Open the project and [enable the plugin](#enable-the-plugin).

<!-- readme-only:end -->

## Build from source

### Without a project

Install the target UE version and its Windows C++ build tools. You need the plugin source to build it. Open **PowerShell** in any folder.

Replace the first three values with the root of the target UE installation, the path to the plugin descriptor, and a new or empty output folder outside the engine and source directories. Automation Tool clears the output folder before building.

~~~powershell
$ue = '<UE_INSTALL_DIR>'
$plugin = '<PLUGIN_SOURCE_DIR>\MarginEditor.uplugin'
$output = '<OUTPUT_DIR>'

& "$ue\Engine\Build\BatchFiles\RunUAT.bat" BuildPlugin "-Plugin=$plugin" "-Package=$output" -TargetPlatforms=Win64
~~~

When the console shows `BUILD SUCCESSFUL`, the output directory contains the packaged plugin.

### In a project

Copy the source to `<Project>/Plugins/MarginEditor/` and build the project’s **Development Editor** target with the intended UE version.

## License

Copies from this repository are covered by the [Margin Editor license](LICENSE).

Copies obtained through Fab are covered by the [Fab Standard License](https://www.fab.com/eula).
