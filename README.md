<div align="center">

<img src="launcher/resources/eclipse/logo-wide.png" alt="Eclipse" width="560">

# Eclipse Launcher

**A dark, clean Minecraft launcher.**

![Windows](https://img.shields.io/badge/Windows-0B0D12?style=for-the-badge&logo=windows11&logoColor=F59E0B)
![Linux](https://img.shields.io/badge/Linux-0B0D12?style=for-the-badge&logo=linux&logoColor=F59E0B)
![C++](https://img.shields.io/badge/C%2B%2B-0B0D12?style=for-the-badge&logo=cplusplus&logoColor=F59E0B)
![Qt 6](https://img.shields.io/badge/Qt_6-0B0D12?style=for-the-badge&logo=qt&logoColor=F59E0B)
![License](https://img.shields.io/badge/GPL--3.0-0B0D12?style=for-the-badge)

</div>

---

## ✦ Features

| | |
|---|---|
| 🌑 **Eclipse design** | Dark blue theme with its own icon set, laid out after [OneClient](https://github.com/Polyfrost/OneLauncher) (GPL-3.0) |
| 🏠 **Home page** | Your selected instance full-screen, one big Launch button and your recent instances |
| 🖼️ **Instance cards** | Art cards with the Minecraft version and mod loader |
| ⚡ **Quick actions** | Hover a card to play, edit or open its folder |
| 🔍 **Search** | Filter your library as you type |
| 🧩 **Mod loaders** | Fabric, Quilt, Forge, NeoForge and vanilla |
| 📦 **Content** | Manage mods, resource packs, shaders, worlds, servers and screenshots |
| ☕ **Java** | Java detection and per-instance settings |

> **Tip:** put a `banner.png` in an instance folder to give its card a custom banner. Without one, the newest screenshot is used.

## ⬇ Download

Get the latest version from **[Releases](../../releases/latest)**.

| File | What it is |
|---|---|
| `EclipseLauncher-Setup.exe` | Windows installer |
| `EclipseLauncher-Windows-x64-Portable.zip` | Windows portable version, no install needed |

The app isn't code-signed yet. If Windows shows *"Windows protected your PC"*, choose **More info → Run anyway**.

> **Early release:** Microsoft sign-in and CurseForge are not enabled in the downloadable build yet.

## 🛠 Build from source

You need CMake, Ninja, Qt 6, a C++ compiler and a JDK (8–17). See `CMakeLists.txt` for the library dependencies.

```bash
git clone --recursive <this-repository>
cd eclipse-launcher
cmake -S . -B build -G Ninja
cmake --build build
```

To enable Microsoft sign-in, add `-D Launcher_MSA_CLIENT_ID=<your-app-id>` using your own approved Azure app.
For CurseForge, use `-D Launcher_CURSEFORGE_API_KEY=<your-key>`.

Windows builds are made by GitHub Actions: push a tag such as `eclipse-v1.0.1`.

## 📄 License

Eclipse Launcher is free software under **[GPL-3.0](LICENSE)**. It contains modified open-source code (modified in 2026);
copyright notices and credits for the original authors are in **[COPYING.md](COPYING.md)** and in the source files.

Eclipse Launcher is not affiliated with Mojang or Microsoft.
