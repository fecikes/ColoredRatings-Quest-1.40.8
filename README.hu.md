# Colored Ratings (Beat Saber 1.40.8, Quest)

🇬🇧 [English](README.md) · 🇭🇺 Magyar (ez az oldal)

Egy kis ModsBeforeFriday mod, ami a játékban kiszínezi a **rankot** (SSS … E) és a **pontszám százalékát**.

<img src="readme-cover.png" alt="Colored Ratings" width="360">

- **Színes rank** zene közben és az eredményképernyőn - minden rankhoz (SSS, SS, S, A, B, C, D, E) külön állítható szín.
- **Színes százalék** zene közben - tetszőleges számú küszöb (1-12, a menüben adhatsz hozzá / törölhetsz), mindegyikhez külön szín (alapértelmezés: 95%+ lila, 90%+ kék, 85%+ piros, 80%+ narancs, 70%+ sárga, alatta fehér). A legmagasabb elért küszöb nyer.
- **Sima színátmenet a százalékhoz** (opcionális) - a szín nem ugrik a küszöböknél, hanem folyamatosan keveredik a tier-színek között (a legalsó tier alatt 10 százalékponton át a "below all tiers" színből úszik be).
- **Szín-presetek** (rank + százalék színek együtt): két beépített (**Default** és **Default 2**) és 3 mentőhely, amiket a játék billentyűzetével át is nevezhetsz, ha többen osztoztok egy headseten. A betöltés lecseréli a mostani színeket, a ki/be kapcsolókhoz nem nyúl.
- Beállítások: **Settings → Mods → ColoredRatings** (kapcsolók, rankonként színválasztó, százalék-küszöbönként csúszka + színválasztó, Add / Remove tier gombok). Minden a `ModData/com.beatgames.beatsaber/Configs/ColoredRatings.cfg` szöveges fájlba is mentődik.

## Telepítés

A [legfrissebb release](../../releases/latest)-ből töltsd le a `ColoredRatings.qmod`-ot, és töltsd fel [ModsBeforeFriday](https://mbf.bsquest.xyz/)-ben. Beat Saber **1.40.8_7379** kell hozzá. Csak Quest 3-on teszteltük.

## Credits

- A projekt váza: [quest-mod-template](https://github.com/Lauriethefish/quest-mod-template)
  (Lauriethefish, danrouse, BobbyShmurner).
- beatsaber-hook, bs-cordl, scotland2, paper2, custom-types és BSML segítségével készült. Köszönet a készítőiknek.

## Licenc

[MIT](LICENSE): használd, módosítsd, add tovább.

A kód Claude (AI) segítségével készült. Nem hivatalos rajongói mod; nincs kapcsolatban a Beat Games, a Meta vagy az Anthropic cégekkel.
