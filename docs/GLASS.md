# RC9 display preview

The four 800 × 480 views are separate touch screens. No map or signal-strength data is implied. The radar uses the existing position projection and scope radius, with a translucent-looking precomposed gradient, thin borders and a cyan sweep. Amber marks selection. Stale aircraft retain the coral warning. Touch targets, age limits and refresh cadence stay unchanged.

The background is #0D1520, panels #182330, active indicators #29D3B8, blue accents #3B82F6 and selection #F5A623 before RGB565 conversion. The night filter still applies to drawing primitives.

Inter Bold headings, JetBrains Mono Regular readouts and existing DM Sans labels share a 2-bit atlas. To regenerate with Pillow, fontTools and Brotli, run:

```
python tools/pack_font.py DMSans_700Bold.ttf Inter_700Bold.ttf jetbrains-mono-latin-400-normal.woff2 > hosyond/main/font.h
```

The JetBrains input is from @fontsource/jetbrains-mono 6.0.1. Include all three OFL notices from hosyond in any distribution. The public build uses fallback weather graphics. The RC8 installer is pinned to RC8. Do not use it to flash this preview.

Before promoting, verify physical touch, night contrast, long callsigns, aircraft near the edge of the scope, frame pacing during HTTPS, and private artwork packaging on the S3. The reference diagram illustrates a jet or piston configuration and does not represent scale aircraft geometry.
