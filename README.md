# Niagara Expression Expander

[中文](#中文) · [English](#english) · [MIT](LICENSE)

在 Niagara 的 Details 面板中，点击行尾的换行图标就能展开整条 HLSL 表达式。再次点击即可收起。

Read and edit long HLSL expressions directly in the Niagara stack. Click the wrap icon at the end of a row to expand it, then click the blue icon to return to one line.

**单行 · Single line**

![单行显示的 Lifetime 表达式，换行图标位于重置按钮右侧](Docs/SingleLine.png)

**展开 · Expanded**

![The same Lifetime expression wrapped across three lines, with the collapse button beside Reset](Docs/Expanded.png)

## 中文

### 安装

本仓库提供 **C++ 编辑器插件源码**，已在 Windows 64 位的 Unreal Engine 5.9.0 上编译和实测。请先安装适用于该引擎版本的 C++ 构建工具，并启用 Niagara。

1. 关闭编辑器，在含有 `.uproject` 的工程目录中运行下面的命令。

   ```sh
   git clone https://github.com/Don-Enone/UE_NiagaraExpressionExpander.git Plugins/NiagaraExpressionExpander
   ```

   也可以[下载源码 ZIP](https://github.com/Don-Enone/UE_NiagaraExpressionExpander/archive/refs/heads/main.zip)，解压后将目录改名为 `NiagaraExpressionExpander` 并放入工程的 `Plugins` 文件夹。检查插件描述文件的路径为 `Plugins/NiagaraExpressionExpander/NiagaraExpressionExpander.uplugin`。

2. 重新打开工程，按提示编译插件。如果使用 IDE，重新生成工程文件并编译项目的 **Development Editor / Win64** 目标。
3. 在 **Edit → Plugins** 中确认已启用 **Niagara Expression Expander**。若编辑器提示重启，请重启后再使用。

### 使用

打开 Niagara System，选中 **Initialize Particle** 等模块。在 **Details** 面板中找到自定义 HLSL 表达式，或在支持表达式的输入菜单中选择 **New Expression**。点击重置按钮右侧的换行图标即可展开。

- 每行可单独展开。文本随可用宽度自动换行，连续长字符串也能折行。
- 保留原生语法高亮和回车提交行为。展开和收起只改变显示，不向表达式插入换行符。
- 普通数值输入不显示这个按钮。展开状态不会写入资产，面板重建后可能恢复单行。

### 兼容性

插件仅在编辑器中加载，使用 Niagara Details 面板的 Slate 控件层级识别完整的表达式行。引擎升级若改变该层级，可能需要适配。其他引擎版本和平台尚未验证。

## English

### Installation

This repository contains the **C++ source** for an editor plugin tested on **Unreal Engine 5.9.0 for Win64**. Install a C++ toolchain for your engine version and enable Niagara.

1. Close the editor. From the directory containing your `.uproject`, run

   ```sh
   git clone https://github.com/Don-Enone/UE_NiagaraExpressionExpander.git Plugins/NiagaraExpressionExpander
   ```

   You can also [download the source ZIP](https://github.com/Don-Enone/UE_NiagaraExpressionExpander/archive/refs/heads/main.zip). Rename the extracted folder to `NiagaraExpressionExpander` and put it in your project's `Plugins` directory. The descriptor should be at `Plugins/NiagaraExpressionExpander/NiagaraExpressionExpander.uplugin`.

2. Reopen the project and rebuild the plugin when prompted. If you use an IDE, regenerate the project files and build your project's **Development Editor / Win64** target.
3. Confirm that **Niagara Expression Expander** is enabled under **Edit → Plugins**. Restart the editor if prompted.

### Usage

Open a Niagara System and select a module such as **Initialize Particle**. In **Details**, find a custom HLSL expression or choose **New Expression** from a supported input's menu. Click the wrap icon to the right of Reset.

- Expand each row independently. Text wraps to the available width, including long strings without spaces.
- Syntax highlighting and Enter to commit keep working. Toggling the display leaves the HLSL unchanged.
- Ordinary numeric inputs have no toggle. Expansion state is local to the row and may reset when the panel rebuilds.

### Compatibility

The plugin runs only in the editor. It identifies full expression rows by the Slate widget hierarchy in Niagara's Details panel. Changes to that hierarchy may require adjustments. Other engine versions and platforms are untested.

## License

[MIT](LICENSE) © 2026 Don-Enone
