# Styles, metrics and images

[Style sources](../Lib/Appearance/Styles) are inputs to the build. CMake runs [the generator](../Lib/Appearance/Styles/GenerateStyle.cmake) on the build host, including when cross-compiling. Generated C++ lives in the build tree. No runtime parser or style files are required for deployment.

## Changing a control

Change the named button variant in [Buttons.style](../Lib/Appearance/Styles/Buttons.style). A derived button may inherit a single base. Use dimensions in logical pixels and color roles from the palettes.

```text
pathButton: Button {
    size: 34px;
    iconSize: 20px;
    radius: 6px;
    foreground: primaryText;
    hover: surfaceHover;
}
settingsPathButton: Button(pathButton) {
    radius: 6px;
}
```

Define each color role in [Main](../Lib/Appearance/Styles/Main.palette), [Dark](../Lib/Appearance/Styles/Dark.palette) and [Light](../Lib/Appearance/Styles/Light.palette) as `#AARRGGBB`. Use the same typed variant to size and draw a control. Check keyboard focus, the hit area, translation and disabled colors after a visual change. An unknown field, missing role, invalid length or inheritance cycle fails generation. Run `ctest --test-dir build -R 'style_generator|compiled_button_styles' --output-on-failure`.

## Scaling and caching

Keep layout and mouse positions in Qt logical units. An 18-unit icon requested at DPR 1.25 still occupies 18 units. Supply the ratio once to QIcon. A custom offscreen buffer of the same size reserves 23 physical pixels per side, carries the original DPR, and clips to the intended bounds.

The style holds up to 2 MiB of icon pixels. It resolves the tint before lookup and preserves multicolor artwork. Tabs may use one transient 4 MiB snapshot, released on invalidation or completion. See [rendering](Rendering.md) for the capture boundary. Neither budget includes Qt objects or driver allocations.

## Embedding

The manager can run alongside an existing application theme. Explicit application of `AppTheme::applyTo` changes the entire QApplication, including tooltip defaults. The two path variants use generated button definitions. Other control families still use [grouped metrics](../Lib/Appearance/Metrics).
