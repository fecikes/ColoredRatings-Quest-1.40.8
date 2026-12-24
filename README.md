# Colored Ratings (Beat Saber 1.40.8, Quest)

🇬🇧 English (this page) · 🇭🇺 [Magyar](README.hu.md)

A small ModsBeforeFriday mod that colors the **rank** (SSS … E) and the **score percentage** in-game.

<img src="readme-cover.png" alt="Colored Ratings" width="360">

- **Colored rank** in song and on the results screen - a separate, configurable color for every rank (SSS, SS, S, A, B, C, D, E).
- **Colored percentage** in song - any number of thresholds (1-12, add/remove them in the menu), each with its own color (defaults: 95%+ purple, 90%+ blue, 85%+ red, 80%+ orange, 70%+ yellow, below: white). The highest reached threshold wins.
- **Smooth percentage colors** (optional) - instead of jumping at each threshold, the color blends continuously between the tier colors (and fades in from the "below all tiers" color over the 10 percentage points under the lowest tier).
- **Color presets** (rank + percentage colors together): two built-in ones (**Default** and **Default 2**) and 3 save slots you can rename with the in-game keyboard, handy when several people share a headset. Loading a preset replaces the current colors, the on/off switches stay as they are.
- Settings menu: **Settings → Mods → ColoredRatings** (toggles, one color picker per rank, one slider + color picker per percentage tier with Add / Remove tier buttons). Everything is also stored in the plain text file `ModData/com.beatgames.beatsaber/Configs/ColoredRatings.cfg`.

## Install

Download `ColoredRatings.qmod` from the [latest release](../../releases/latest) and upload it in [ModsBeforeFriday](https://mbf.bsquest.xyz/). Requires Beat Saber **1.40.8_7379**. Only tested on a Quest 3.

## Credits

- Project scaffold: [quest-mod-template](https://github.com/Lauriethefish/quest-mod-template)
  (Lauriethefish, danrouse, BobbyShmurner).
- Built with beatsaber-hook, bs-cordl, scotland2, paper2, custom-types and BSML. Thanks to their authors.

## License

[MIT](LICENSE): use it, change it, share it.

The code was written with Claude (AI). This is an unofficial fan mod, not affiliated with or endorsed by Beat Games, Meta or Anthropic.
