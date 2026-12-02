# Physics Sandbox

一个用 [raylib](https://www.raylib.com/) 写的 2D 物理沙盒，用于直观演示高中/大学基础力学：重力、摩擦、弹力、绳子张力、受力图。

> 想加截图的话，把游戏窗口截图存成 `docs/screenshot.png`，然后在上面这行下面插入 `![screenshot](docs/screenshot.png)` 即可。

## 功能

- **物体**：方块、圆球、桌子、木板、弹簧、绳子、钩码、**弹簧测力计**
- **环境**：可调重力、地面倾角、各种接触面的摩擦系数、恢复系数
- **受力可视化**：每个物体上实时绘制重力 / 支持力 / 摩擦力 / 弹簧力 / 推力箭头和数值
- **弹簧测力计**：无质量、**悬浮**在空中（不受重力），鼠标可拖动；机壳在上、**挂钩朝下**，绳子自然垂下不穿过机身；表盘用青色数字实时显示**示数（N）**——即绳子拉它的张力
- **绳子**：有初始长度，受重力自然下垂；两端**不再吸附木板**，而是可以**钩住弹簧测力计**、或**钩住另一根绳子的端点**（不同绳子之间可互钩；同一根绳子的两端不能互钩）
- **钩码**：可挂在绳子上，并**沿绳子滑动**，最终停在最低点；挂在钩着测力计的绳上时，测力计示数等于钩码重力
- **拖拽编辑**：拖动端点、改变绳长、修改质量、修改木板角度等

## 下载

不想自己编译的话，去仓库的 **Releases** 页面下载 `sandbox.exe`（Release 构建，无控制台窗口）。

**单文件、零依赖**：raylib 和 C 运行库都是静态链接（`/MT`），exe 不依赖任何额外的 DLL，Win10/Win11 双击即可运行，不需要装 VC++ 运行库。

## 编译

需要 **Visual Studio 2019/2022/2026**（安装"使用 C++ 的桌面开发"工作负载）。

raylib 已经内置在 `third_party/raylib`（raylib 6.2，win64 msvc16 静态库），**不需要额外下载或配置**。

### 用 Visual Studio

1. 打开 `sandbox.sln`
2. 选择 `x64` + `Debug`（或 `Release`）
3. 按 `F5` 编译并运行

生成的 exe 在 `x64\Debug\sandbox.exe` 或 `x64\Release\sandbox.exe`。

### 用命令行

在"Developer Command Prompt for VS"里：

```bat
msbuild sandbox.sln /p:Configuration=Release /p:Platform=x64
```

### 关于工具集

工程里写的是 `$(DefaultPlatformToolset)`，会自动使用你当前安装的 VS 的默认工具集，所以换了 VS 版本也不用改工程。

## 目录结构

```
├─ GameApp.cpp / GameApp.h   # 全部逻辑：物理、渲染、UI
├─ main.cpp                  # 入口
├─ sandbox.sln / .vcxproj    # Visual Studio 工程
├─ third_party/raylib/       # 内置 raylib 头文件与静态库
└─ .github/workflows/        # CI：推送到 GitHub 后自动编译出 exe
```

## 云端构建与发布

每次 push 到 `main`，GitHub Actions 会自动在 Windows 上编译 Release 版：

- **构建结果**：仓库 **Actions** → 对应那次运行 → 底部 **Artifacts** 下载（需登录，保留 90 天）
- **正式发布**：推一个 `v` 开头的 tag，会自动创建 Release 并附上 exe

```bash
git tag v1.0.0
git push origin v1.0.0
```

## 操作

- 从右侧 **1. Objects** 拖到左侧画布即可创建物体，松手时放置
- 点击物体选中，右侧 **3. Selection** 可修改质量、推力、摩擦、绳长、木板角度等，改完按 **Apply**
- **弹簧测力计**：从 Objects 拖出后悬浮在空中，鼠标拖动它移动；把绳子端点拖到它的挂钩上即可钩住，表盘显示示数
- **绳子**：两端未钩住时处于"手拿住"状态，拖任一端**靠近测力计挂钩或另一根绳子的端点**即自动钩住并开始下垂；木板不再吸附绳子
- **钩码**：拖到绳子上松手即挂住，会自动滑到绳子最低点；绳子上挂着钩码时，钩住它的测力计会显示对应示数
- **Delete** 删除选中对象；`F11` 全屏

## 许可

- 本项目代码：未指定许可证（默认保留所有权利），如需开源请自行添加 `LICENSE`
- raylib：zlib 许可证，见 `third_party/raylib/LICENSE`
