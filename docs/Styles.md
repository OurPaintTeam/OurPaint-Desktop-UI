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

## SVG colors

For a single-color symbol set `color="#D8D8F6"` on the SVG root and use `stroke="currentColor"` or `fill="currentColor"` on its shapes. Qt resolves this value inside the SVG. The root color keeps a standalone preview legible. The application style supplies the runtime color.

Load monochrome resources with `UI::maskIcon` and draw them through AppStyle. The style uses the foreground role for the current variant, or `disabledText` when unavailable. The same geometry works in Main, Dark and Light. Load multicolor artwork such as the application logo with a regular QIcon. Do not mark multicolor art as a mask.

[IconPixmapCache](../Lib/Appearance/IconPixmapCache.cc) first looks up the finished QPixmap. A new color can reuse a cached Alpha8 QImage. Its key separates icon identity, logical size, DPR, mode and state. A theme change drops colored pixmaps and preserves declared masks. A palette-dependent fallback also keys the mask by palette. Mask rows include alignment padding. Masks and pixmaps share the 2 MiB limit in a 1 to 4 split, each with least-recently-used eviction.

Test with `ctest --test-dir build -R 'svg_mask_reuse|themed_svg_icons|icon_pixmap_budget' --output-on-failure`.

## Scaling and caching

Keep layout and mouse positions in Qt logical units. An 18-unit icon requested at DPR 1.25 still occupies 18 units. Supply the ratio once to QIcon. A custom offscreen buffer of the same size reserves 23 physical pixels per side, carries the original DPR, and clips to the intended bounds.

Tabs may use one transient 4 MiB snapshot, released on invalidation or completion. See [rendering](Rendering.md) for the capture boundary. Neither budget includes Qt objects or driver allocations.

## Embedding

The manager can run alongside an existing application theme. Explicit application of `AppTheme::applyTo` changes the entire QApplication, including tooltip defaults. The two path variants use generated button definitions. Other control families still use [grouped metrics](../Lib/Appearance/Metrics).
