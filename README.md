# mod-retail-felguard-glyph

**English** | [中文](README_CN.md)

A module for AzerothCore-wotlk that implements the retail WoW feature where a Warlock's Felguard dynamically switches its weapon transmog based on the two-handed weapons in the player's bags.

Simply place two-handed weapons—or one-handed weapons with offhand shields (optional)—into your bags, and your Felguard's weapon appearance will randomly change each time you summon it.

![Screenshot](https://github.com/user-attachments/assets/a37690e9-c966-4fa4-8c38-0de00efa125d)

## How to Use

1. Clone this repository into the `modules` directory of the official `azerothcore-wotlk` source code.
2. Compile the core.
3. Rename `mod_retail_felguard_glyph.conf.dist` to `mod_retail_felguard_glyph.conf` in your server's configuration directory.

## Additional Features

- Configure whether one-handed weapons are included in the transmog pool.
- Configure whether offhand shields are included in the transmog pool.
- Configure whether the effect requires the **Glyph of Felguard** to be equipped, just like in retail WoW.
