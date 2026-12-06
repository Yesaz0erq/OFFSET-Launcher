# OFFSET Launcher

[English](#english) · [中文](#中文)

---

<a id="english"></a>

## English

**OFFSET Launcher (v1.2.0)** is an ultra-lightweight, native **x86 assembly (FASM)** Minecraft: Java Edition launcher for 64-bit Windows 10/11 — zero .NET / JVM / Electron runtime overhead (~500 KiB single executable).

[Download Windows Launcher (OFFSET.exe)](https://github.com/Yesaz0erq/OFFSET-Launcher/raw/refs/heads/main/downloads/OFFSET.exe)

### Highlights & Features

- **Unified Version Hub & Prism-Style Upgrade/Downgrade**: Master-detail version workspace integrating overview, quick folder shortcuts, per-version Java/RAM/isolation settings, **Minecraft game version & loader upgrade/downgrade** (Vanilla ↔ Fabric / Forge / NeoForge / Quilt with atomic rollback), and recoverable version deletion (`.offset-version-trash/`).
- **Pure Modrinth Integration & Prism-Style Mod Management**: No CurseForge API key required. Browse and sort Modrinth mods & modpacks (with automatic MCIM mirror fallback), batch-check local mod updates via SHA-1, one-click update all, and **upgrade/downgrade individual local mods** across current or all Minecraft versions with reversible `.offset-trash` backups.
- **PCL-CE-Inspired Chinese Search**: Built-in Chinese/Traditional/Pinyin/initials alias dictionary (300+ popular mods & modpacks), multi-token AND & fuzzy similarity matching, direct Modrinth URL paste, exact-match boosting, and automatic MCIM Chinese descriptions.
- **Broad Modpack Interoperability (Prism-Compatible) & Complete Standalone Packages**:
  - Import & export **Modrinth (`.mrpack`)**, **CurseForge (`.zip`, keyless via MCIM + Modrinth SHA-1 fallback)**, **Prism / MultiMC (`.zip`)**, and **MCBBS (HMCL / PCL `.zip`)**.
  - **Import Complete Package from Prism Launcher / PCL**: Enter or browse any existing **Prism Launcher / MultiMC** or **PCL / HMCL / `.minecraft`** launcher root directory to auto-discover installed instances/versions and import the full game version, loader, mods, configs, resource packs, and saves into an isolated OFFSET instance (reusing local libraries & assets offline whenever available, never importing account credentials).
  - **Export Complete Package (with Bundled Launcher)**: Export any installed version as a self-contained portable `.zip` containing **`OFFSET.exe`**, a portable pre-selected `offset.ini` (zero credentials or host paths), version JSON/JAR, required libraries & assets, and selected mods/configs/saves — ready to extract and play on another Windows PC or re-import into OFFSET.
  - Auto-creates a root **`extra-mods/`** folder beside `OFFSET.exe` and scans `extra-mods/`, the archive folder, `%USERPROFILE%\Downloads`, and bundled `overrides/` by both filename and SHA-1 (matching browser-renamed files like `(1).jar`).
  - **Prism-style blocked mod handling**: downloads all available mods first, **automatically opens browser download pages** for distribution-restricted or unreachable mods, and lets you resume seamlessly after downloading or **skip unavailable mods** (generating `missing-mods.txt` with direct download links for manual addition).
- **Minecraft & Mod-Inspired Themes**: 6 full Light / Dark / System themes with bespoke procedural hero artwork, backdrops, and UI geometry — **Blueprint** (customizable HEX colors), **Minecraft** (3D pixel bevels & Overworld scene), **Create** (brass cogwheels & andesite workshop), **Twilight Forest** (twilight portal & firefly canopy), **Mekanism** (osmium reactor core & cyan HUD), and **Applied Energistics 2** (ME Controller & Fluix crystals).
- **Responsive Non-Blocking UI**: Switch languages (`中文 / EN / 日本語`), customize themes, inspect logs, and open folders even while downloads or installs are running.
- **Authentication & Utilities**: Microsoft account login, **third-party skin site / Yggdrasil (`authlib-injector`) authentication** (supports LittleSkin preset, custom HTTPS servers, `X-Authlib-Injector-API-Location` ALI auto-discovery, Base64 prefetched metadata, multi-character profile switching, automatic SHA-256-verified `authlib-injector.jar` caching, DPAPI-encrypted token persistence without storing passwords, and third-party skin preview/export), offline mode, skin viewer/manager, server list status ping, crash & launch log viewer, and automatic local Java detection.

### Build from Source

Requires Windows PowerShell, FASM 1.73.32 (in `tools/`), and 64-bit Java (for launching Minecraft).

```powershell
.\build.ps1
.\package.ps1
```

Build artifacts are written to `dist/`. Sources live in `src/`, and FASM headers live in `tools/`.

---

<a id="中文"></a>

## 中文

**OFFSET Launcher（v1.2.0）** 是一个使用原生 **x86 汇编（FASM）** 编写的 Minecraft Java 版启动器，面向 Windows 10/11 64 位系统，无需任何 .NET / Electron 运行时（单文件约 500 KiB）。

[下载 Windows 启动器（OFFSET.exe）](https://github.com/Yesaz0erq/OFFSET-Launcher/raw/refs/heads/main/downloads/OFFSET.exe)

### 功能特性

- **一体化版本管理与 Prism 风格升降级**：主从分栏版本中心整合概览、快捷目录、每版本独立 Java/内存/隔离设置，支持 **Minecraft 游戏版本升降级**、**纯净原版 ↔ Fabric / Forge / NeoForge / Quilt 互转**、加载器版本升降级与一键回滚，以及可恢复的版本移除（`.offset-version-trash/`）。
- **纯 Modrinth 模组中心 & 模组版本升降级**：彻底移除 CurseForge API Key 依赖（内置 MCIM 镜像自动容错）；支持按相关度/下载量/更新时间排序，基于 SHA-1 批量检查本地模组更新、一键全部更新，以及单个模组的**历史版本升级/降级**（旧文件自动移入 `mods/.offset-trash` 可恢复）。
- **参考 PCL-CE 的中文搜索增强**：内置 300+ 热门模组与整合包中文/繁体/全拼/首字母词库，支持多词匹配、拼音及模糊纠错、粘贴 Modrinth 链接直达、精准命中置顶，以及中文界面下自动拉取 MCIM 中文简介。
- **高兼容整合包互通 & 完整包导入/导出**：支持 Modrinth、CurseForge、Prism / MultiMC 与 MCBBS 互通；新增**从现成 Prism Launcher / PCL 启动器根目录导入完整包**与**导出自带启动器的完整便携包**；自动创建根目录 `extra-mods/` 文件夹并支持受限模组自动打开网页下载或跳过。
- **Minecraft 与模组风格多主题**：内置 6 套支持浅色 / 深色 / 跟随系统的完整主题——**蓝图**（支持自定义 HEX 配色）、**Minecraft**（3D 立体方块按钮与分层主世界景观）、**机械动力（Create）**、**暮色森林（Twilight Forest）**、**通用机械（Mekanism）**、**应用能源（AE2）**，每套均配有专属主视觉插画与底纹。
- **加载不卡界面**：下载或安装进行时仍可自由切换语言、调整个性化主题、浏览日志与打开目录。
- **多种登录方式与实用工具**：支持 **Microsoft 正版登录**、**第三方皮肤站外置登录（Yggdrasil / `authlib-injector`）**（内置 LittleSkin 一键预设、支持自定义 HTTPS 皮肤站与 `X-Authlib-Injector-API-Location` 自动发现、Base64 元数据预取、多角色切换、自动下载并 SHA-256 校验 `authlib-injector.jar`、Windows DPAPI 加密会话且绝不保存明文密码、外置皮肤预览与导出）以及离线启动；另含皮肤预览管理、游戏目录与本机 Java 自动检测、服务器状态列表与崩溃日志查看器。

### 整合包互通

在「整合包 → 导入整合包」选择本地文件，可预览包名、Minecraft 版本、加载器、下载项和包内文件数。实例目录名支持中文并自动清洗非法字符；重新选择同一个包和目录可基于 `.offset-stage` 缓存断点续传；已有完整实例时会自动建议带编号的新目录。在「整合包 → 导入完整包」可直接输入或选择现成的 **Prism Launcher / MultiMC** 或 **PCL / HMCL / `.minecraft`** 启动器根目录，自动扫描所有实例与版本并完整导入游戏核心、模组、配置与存档（优先复用本地依赖库与资源，绝不导入账号凭证）。在「整合包 → 导出整合包」可选择已安装的版本、目标格式（含**完整包（含启动器）**）及内容（存档与服务器列表可单独勾选）。

| 导入与导出格式 | 文件内容 |
| --- | --- |
| Modrinth `.mrpack` | 读取 `modrinth.index.json`，校验 SHA-1 / SHA-512 并下载文件，依次应用 `overrides/` 和 `client-overrides/`。支持导出客户端实例。 |
| CurseForge ZIP | 读取 `manifest.json` 和覆盖目录，无密钥通过 MCIM 公共镜像解析元数据，并对受限模组自动尝试 Modrinth SHA-1 回退与包内 `overrides/` 检测。支持自动扫描根目录 `extra-mods/`、整合包目录及「下载」目录（含浏览器自动重命名的 `(1).jar` SHA-1 匹配）。 |
| Prism Launcher / MultiMC ZIP | 读取 `mmc-pack.json`、`instance.cfg` 和 `.minecraft/` 或 `minecraft/`，兼容常见组件与加载器配置。 |
| MCBBS ZIP（HMCL / PCL） | 读取 `mcbbs.packmeta` 或含 `addons` 的 `manifest.json`，校验内置文件 SHA-1 并解析依赖，导出时生成 MCBBS 与 CurseForge 双清单。 |
| 启动器完整包导入（Prism / PCL） | 输入现成 Prism Launcher / MultiMC 或 PCL / HMCL / `.minecraft` 启动器根目录即可自动识别全部版本/实例并迁移至独立实例目录，自动跳过敏感账号文件。 |
| 完整便携包导出（含启动器 ZIP） | 打包 `OFFSET.exe` 启动器本体、免路径便携 `offset.ini`（不含任何登录令牌）、版本 JSON/JAR、所需 `libraries/` 与 `assets/` 以及选定的 `mods/`、`config/`、存档与服务器列表，解压即可运行或重新导入。 |

**无法自动下载的模组处理（参考 Prism Launcher）**：
- 启动器会在根目录自动新建 `extra-mods/` 文件夹，放入手动下载的 `.jar` 即可自动识别。
- 当整合包包含作者限制第三方下载或暂时无法直连的模组时，导入器会先完成其余全部可下载模组，随后**自动在浏览器打开缺失模组的官方下载页面**；下载完成后点「是」即可从下载目录或 `extra-mods/` 自动识别续传，也可点「否」或开启「跳过无法下载的模组」直接完成导入，并在实例目录生成带下载链接的 `missing-mods.txt` 以便稍后手动放入 `mods/`。

### 构建

需要 Windows PowerShell、FASM 1.73.32 和 64 位 Java（运行 Minecraft 时使用）。

```powershell
.\build.ps1
.\package.ps1
```

构建产物位于 `dist/`。启动器源码位于 `src/`，FASM 运行时和头文件位于 `tools/`。

### 许可 / License

项目代码采用仓库中的 `LICENSE`。第三方组件和许可见 `THIRD_PARTY.md`。
