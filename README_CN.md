# mod-retail-felguard-glyph

[English](README.md) | **中文**

一个 AzerothCore 的模块，实现了正式服中恶魔卫士按背包中的双手武器切换自身武器幻化的功能。

只需要将双手武器、单手+副手盾牌（可选）物品加入背包，武器幻化即会在每次召唤恶魔卫士时随机更换。

![Screenshot](https://github.com/user-attachments/assets/a37690e9-c966-4fa4-8c38-0de00efa125d)

## 使用方法

1. 克隆仓库到 `azerothcore-wotlk` 官方源码的 `modules` 目录。
2. 编译。
3. 将服务端配置文件目录的 `mod_retail_felguard_glyph.conf.dist` 重命名为 `mod_retail_felguard_glyph.conf`。

## 额外功能

- 配置是否将单手武器纳入幻化池。
- 配置是否将盾牌副手纳入幻化池。
- 配置效果是否如正式服一样绑定“恶魔卫士雕文”。
