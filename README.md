<p align="center"><img src="images/logo-wide.png" alt="Skyline mod menu" width="100%"></p>

<p align="center">
  <b>Skyline Mod Menu v0.5.1 简体中文增强版（PengVIn 原生 Mod）</b><br>
  <a href="https://github.com/zhaolohan/Skyline-Menu-ZH/releases/latest"><b>下载 Release</b></a> ·
  <a href="#新增功能">新增功能</a> ·
  <a href="#安装方式">安装方式</a> ·
  <a href="#从源码编译">从源码编译</a> ·
  <a href="README_EN.md">English README (上游原版)</a>
</p>

> 本仓库基于上游 [IamN4m3l3ss/Skyline-Menu](https://github.com/IamN4m3l3ss/Skyline-Menu) `v0.5.1`（MIT 协议）进行简体中文化与原生屏幕滤镜增强，仅适用于单人离线环境（GTA VI 1.0.2.1 + PengVIn）。使用前请自行备份存档。

---

## 新增功能

### 1. 完整简体中文界面 & 一键中英切换
- **无侵入渲染层汉化**：完整覆盖全部主菜单、子页面、提示（Toast）、按键绑定冲突提示、载具/武器/衣柜名称等，同时保持原版英文配置键（`menu.ini`）与快捷键配置 100% 兼容。
- **动态加载系统 CJK 字体**：运行时自动查找系统 Noto Sans CJK SC 字体并合并进 ImGui 字体图集，不内嵌大体积字体文件，中英文混排清晰对齐。
- **随时切换语言**：可在 **设置 → 外观 → 语言（Language）** 中随时在简体中文与英文原版间切换。

### 2. 原生「屏幕滤镜」（去除黄绿滤镜与暗角，无需 VISE）
位于 **视觉 → 屏幕滤镜（View → Screen Filters）**，直接在 Skyline 内部通过特征码定位游戏 TimeCycle 更新函数与平滑色温状态，零外挂依赖、无额外进程开销：

- **去除黄绿滤镜**：同时接管 `color_temperature_target` / `color_temperature_tint` 及其内部平滑状态，避免只改 TimeCycle 数组不生效的问题。
- **独立去黄 / 去绿实时滑块**（`0%–100%`，步进 `5%`，自动保存至 `menu.ini`）：
  - **去黄强度**（默认 **`30%`**）：控制黄 ↔ 蓝轴去除比例，数值越高越冷蓝。
  - **去绿强度**（默认 **`30%`**）：控制绿 ↔ 品红轴去除比例，数值越高越偏品红。
  - 按百分比基于游戏每帧实时值削减，保留晴天/黄昏/室内/夜晚的自然光影过渡，不会拉成死冷偏紫。
- **去除暗角与黑边**：同时中和径向暗角、屏幕顶部/边缘动态压暗与垂直/水平静态渐变。
- **去除胶片颗粒 / 去除镜头特效（色散与畸变） / 去除热浪扭曲**：独立开关，按需启用。
- **临时恢复原版对比**：不持久化保存，选中后按 `F8` 即可绑定快捷键（如 `U`），游戏内一键瞬间前后对比。

---

## 安装方式

### 前置要求
- Linux 环境下的 **PengVIn**（已加载 GTA VI `1.0.2.1`）。
- 建议系统已安装 Noto CJK 字体（用于正常显示简体中文），例如：
  - Arch / CachyOS：`sudo pacman -S noto-fonts-cjk`
  - Ubuntu / Debian：`sudo apt install fonts-noto-cjk`

### 覆盖安装步骤
1. **先备份原版**（请把备份放在 `mods/` 目录之外，避免 PengVIn 重复加载）：
   ```bash
   mkdir -p ~/.local/share/PengVIn/mods-backup/skyline-en-0.5.1
   cp ~/.local/share/PengVIn/mods/skyline/skyline.so \
      ~/.local/share/PengVIn/mods-backup/skyline-en-0.5.1/
   ```
2. 前往 [Releases](https://github.com/zhaolohan/Skyline-Menu-ZH/releases/latest) 下载 `skyline.so`（可对照 `SHA256SUMS.txt` 校验完整性）。
3. 确认游戏**已完全退出**后替换：
   ```bash
   cp skyline.so ~/.local/share/PengVIn/mods/skyline/skyline.so
   ```
4. 重新启动游戏，按菜单键打开 Skyline：
   - 切换语言：**设置 → 外观 → 语言**
   - 调节滤镜：**视觉 → 屏幕滤镜**（推荐先开启 **去除黄绿滤镜** + **去除暗角与黑边**，再根据显示器观感微调 **去黄强度 / 去绿强度**）。

---

## 从源码编译

### 直接编译本仓库
需要 `cmake`、`ninja`、`g++`（支持 C++20）与 Vulkan SDK 头文件（`VULKAN_SDK`）：
```bash
./build.sh
```
编译产物位于 `build/out/skyline.so`，构建脚本会自动执行官方 4 项 Release 检查（仅导出 `pengvin_mod_entry`、无缺失共享库、无禁用系统调用符号、GLIBC 符号 ≤ `2.38`）。

### 使用源码补丁（供审计或对照原版）
每个 Release 同时附带干净的 `skyline-zh-nofilter-v0.5.1.patch`，可直接应用于原版 `Skyline-Menu v0.5.1` 源码树：
```bash
git apply skyline-zh-nofilter-v0.5.1.patch
# 或
patch -p1 < skyline-zh-nofilter-v0.5.1.patch
```

---

## 致谢与协议

- **上游项目**：[IamN4m3l3ss/Skyline-Menu](https://github.com/IamN4m3l3ss/Skyline-Menu)（v0.5.1）
- **思路参考**：感谢 [letilav0/VISE](https://github.com/letilav0/VISE) 与 [keiranross/nofilter](https://github.com/keiranross/nofilter) 在 GTA VI 1.0.2.1 TimeCycle 机制与滤镜变量方面的公开研究；本项目的 `src/features/nofilter.{h,cpp}` 基于 Skyline 原生架构从零以 C++ 实现，并补全了平滑色温状态的定位与独立双轴强度调节。
- **开源协议**：本项目沿用上游 [MIT License](LICENSE)。
