# balatro-autoplay-skill

[English](README.en.md)

一个给 Claude 用的 skill，让它玩《小丑牌》（Balatro）：

- **算牌**：告诉它手牌、小丑和目标分，它算出每种出牌和弃牌的过关概率，给出最好的选择。不需要打开游戏。
- **代打**：在 Mac 上控制 Steam 版游戏，从选牌组一直打到通关。

## 战绩

开发过程中一共打了 77 局，通关 64 局，胜率 83%，平均每局 79 分钟。15 个牌组的白注全部通关。

| 难度 | 局数 | 通关 |
|---|---|---|
| 白注 | 12 | 10 |
| 红注 | 10 | 10 |
| 绿注 | 9 | 9 |
| 黑注 | 10 | 9 |
| 蓝注 | 11 | 8 |
| 紫注 | 8 | 8 |
| 橙注 | 11 | 7 |
| 金注 | 6 | 3 |

这些对局用的是边打边改的策略和每局专用的算牌程序。仓库里的通用版算牌程序是之后重写的，已经用实际得分核对过，但还没有用它打过完整的一局。

## 安装

1. 点本页的 Code → Download ZIP，下载后解压。
2. 把里面的 `balatro-autoplay` 文件夹单独压缩成 zip（压缩文件夹本身，不是里面的文件）。
3. 在 Claude 里上传这个 zip，位置见[官方说明](https://support.claude.com/en/articles/12512180-use-skills-in-claude)。

只用 Claude Code 的话，把 `balatro-autoplay` 文件夹复制到 `~/.claude/skills/` 就行。

需要的条件：

- 算牌：Claude 能运行命令，并且有 C++17 编译器。
- 代打：Mac、Steam 版 Balatro（英文界面），以及 Claude 桌面版的电脑控制功能。

## 怎么用

直接对 Claude 说：

> 这手牌该怎么出？红桃 A K 9 5、黑桃 2、梅花 3 8、方块 7，还差 280 分，剩 1 次出牌 1 次弃牌

> 帮我打 Balatro，用 Checkered 牌组把白注到金注都通关，我说暂停再停

代打时 Claude 会独占鼠标，每次开始前需要你同意控制授权。一局通常要一两个小时，也会消耗很多用量：最近三局每局 121 到 145 次请求。

## 单独使用算牌程序

```bash
c++ -O3 -std=c++17 -pthread -o balatro_solver balatro-autoplay/scripts/balatro_solver.cpp
./balatro_solver advise --hand "AH,KH,9H,5H,2S,3C,7D,8C" --target 280 --hands 1 --discards 1
```

```
DISCARD  2S 3C 7D 8C                        win  64.6% (+-1.2)
```

概率来自随机模拟，每次运行会差一两个百分点。`./balatro_solver help` 列出全部参数，`./balatro_solver jokers` 列出支持的小丑。

## 文件

| 位置 | 内容 |
|---|---|
| `balatro-autoplay/SKILL.md` | 主流程 |
| `balatro-autoplay/references/` | 策略、Boss 应对、计分规则、界面坐标 |
| `balatro-autoplay/scripts/balatro_solver.cpp` | 算牌程序 |
| `tests/` | 测试：18 个实际得分和 26 条手算规则。运行 `bash tests/run_tests.sh` |

## 已知限制

- 界面坐标只在一台 Mac 上量过，换屏幕后要先校准，方法写在 `references/ui-coordinates.md` 开头。
- 算牌程序不模拟卡牌被销毁、复制，以及少数小丑的成长。幸运牌等随机效果按平均值算。
- 没有直接支持的小丑，可以用 `X:`、`Mult:`、`Chips:` 填它当前的加成。

## 说明

非官方项目，与 Balatro 的开发者 LocalThunk 和发行商 Playstack 无关。仓库里不含游戏的图片、音乐或代码，玩游戏需要自己购买正版。

## 许可证

Copyright (C) 2026 the balatro-autoplay-skill authors

本项目使用 [GPL-3.0](LICENSE)。你可以使用、修改和再发布，但发布修改版时必须同样以 GPL-3.0 公开源代码。
