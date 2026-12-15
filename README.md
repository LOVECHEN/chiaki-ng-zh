
![chiaki-ng Logo](gui/res/chiaking-logo.svg)

# [chiaki-ng](https://chiaki-ng.github.io/chiaki-ng/)

> ## chiaki-ng-zh（多语言版）
>
> 基于上游 [chiaki-ng](https://github.com/chiaki-ng/chiaki-ng) 的独立仓库，增加界面多语言：
>
> - **自动适配**：首次启动按系统语言自动选择（简体中文 / 繁體中文 / English）。
> - **手动切换**：设置 → 通用 → 语言，即时生效，无需重启。
> - 下载：[Releases](https://github.com/LOVECHEN/chiaki-ng-zh/releases)，或 [Actions](https://github.com/LOVECHEN/chiaki-ng-zh/actions/workflows/build-zh.yml) 中每次构建的 artifact（Windows / macOS arm64 / Linux AppImage x64·arm64）。
>
> 翻译维护：只需编辑 `gui/translations/chiaki_zh_CN.ts`；繁体由 CI 用 OpenCC（s2twp）自动生成，`.qm` 由 CI 的 lrelease 编译。新增语言：放入 `chiaki_<代码>.ts` 并在 `gui/src/translation.cpp` 的语言表里加一行。源码字符串变化后手动运行 `Update translation sources (lupdate)` workflow。


An open source PlayStation remote play project serving as the next-generation of Chiaki with improvements and ongoing support now that the original Chiaki project is in maintenance mode only. [Click here to see the accompanying site for documentation, updates and more](https://chiaki-ng.github.io/chiaki-ng/).

## Discord
[chiaki-ng community Discord](https://discord.gg/tAMbRuwXDH)

## Official downloads
Only download chiaki-ng from these sources:

- [GitHub Releases](https://github.com/chiaki-ng/chiaki-ng/releases)
- [Flathub](https://flathub.org/apps/io.github.streetpea.Chiaki4deck)
- winget: `winget install --id=StreetPea.chiaki-ng -e`
- Homebrew: `brew install --cask streetpea/streetpea/chiaki-ng`

Other websites offering chiaki-ng downloads, such as chiaki-ng.com, are not run by this project, and we can't vouch for the files they serve.

## Disclaimer
This project is not endorsed or certified by Sony Interactive Entertainment LLC.

Chiaki is a Free and Open Source Software Client for PlayStation 4 and PlayStation 5 Remote Play
for Linux, FreeBSD, OpenBSD, Android, macOS, Windows, Nintendo Switch and potentially even more platforms.
