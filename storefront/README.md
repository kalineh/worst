# Steam storefront

Store page for **The Worst Game in the World** (Mr Crops). Steam app **5880770**,
store admin **1521497**. Launch price **$2.22 USD**.

## What lives here

| Path | Purpose |
| --- | --- |
| [storepage_1521497_all.json](storepage_1521497_all.json) | The one all-languages store text file. |
| `main.png` | Key art source, 1920x1080, no lettering. |
| `logo.png` | Transparent wordmark, set in the game's LuckiestGuy font. |
| `preview.jpg` | Contact sheet of every capsule, for review. |
| `steam/` | Upload-ready exports, one file per Steamworks slot. |
| `patchnotes/` | One Steam event localization CSV per announcement. |

Only the text file exists so far. The art folders appear once the concept art is approved.

## Store text: one file, no copies

All store text for every language lives in **one** file, the Steamworks
all-languages JSON export for the store page's localization item.
Keep no separate draft copy and generate no per-language files. Edit this file directly.

The file name is `storepage_<itemid>_all.json`. The `itemid` is the **store localization
item id** from the Steamworks export. For this game it is **1521497**, the same number as the
store admin id, and different from the app id (5880770).

The first export (Dec 14, 2026) held only the three Windows minimum-requirement fields per
language. This file keeps those fields and adds `app[content][about]` and
`app[content][short_description]`, the same shape as the other Mr Crops store files.
To refresh the schema later, re-export all languages as JSON from the Localization tab and
merge the text back in.

Each language is a flat map of Steam field names:

```json
{
  "itemid": "1521497",
  "languages": {
    "english": {
      "app[content][about]": "[h2]...[/h2][p]...[/p]",
      "app[content][short_description]": "...",
      "app[content][sysreqs][windows][min][osversion]": "...",
      "app[content][sysreqs][windows][min][processor]": "...",
      "app[content][sysreqs][windows][min][graphics]": "..."
    }
  }
}
```

The About text uses Steam BBCode. Short descriptions have a 300-character limit.
Languages that are not translated yet stay in the file with empty strings.
Currently only `english` is filled. The other 11 supported translations
(french, italian, german, spanish, japanese, koreana, polish, brazilian, russian,
schinese, tchinese) follow once the English copy is approved.

## Import into Steamworks

1. Edit the JSON file in place and commit it.
2. In Steamworks open Store Page Admin, then **Localization**, then **Upload Localization**.
3. Choose the JSON file. One upload covers every language.
4. Check the preview in each language you filled, then save.
5. To refresh the schema, re-export all languages as JSON from the same tab and merge
   the text back in. Nothing here goes live until the store page itself is submitted.

Text and art are independent. Either can be refreshed alone.

## Art

Use the same slot-named exports as the other Mr Crops games, dropped into the matching
slot under Store Page Admin, Graphical Assets. File names end in their exact pixel size:

- Header_Capsule_920x430, Small_Capsule_462x174, Main_Capsule_1232x706, Vertical_Capsule_748x896
- Library_Capsule_600x900, Library_Header_920x430, Library_Hero_3840x1240 (no lettering) and a separate transparent Library_Logo
- Page_Background_1438x810, Event_Cover_800x450, Event_Header_1920x622, Broadcast_Side_Panel_155x337
- Community_Icon_184x184, Client_Icon_32x32, Client_Image_16x16, Icon_512x512, Shortcut_Icon_256x256
- Screenshots at 1920x1080 and a 1080p trailer MP4

Key art has no text. The logo is a separate transparent PNG.

Valve documents the dimensions in the
[store](https://partner.steamgames.com/doc/store/assets/standard),
[library](https://partner.steamgames.com/doc/store/assets/libraryassets),
[icon](https://partner.steamgames.com/doc/store/assets/community) and
[event](https://partner.steamgames.com/doc/store/assets/eventassets) guides.

## Patch notes

Keep one Steam event localization CSV per announcement in `patchnotes/`. Copy a
previous file, then fill in the title, body, subtitle and summary for each language.
Steam event CSVs use `korean` where the store JSON uses `koreana`.
