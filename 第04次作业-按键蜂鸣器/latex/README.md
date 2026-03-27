# 实验报告编译说明

本项目包含一份基于 XeLaTeX 的中文实验报告 `report.tex`，引用了 `image/` 目录下的图片。

## 环境准备
- TeX 发行版：推荐 MiKTeX 或 TeX Live（需包含 `ctex` 宏包）。
- 编译引擎：XeLaTeX。
- 操作系统：Windows（PowerShell）。

## 快速编译
在 PowerShell 中进入本项目目录后执行：

```powershell
# 第一次使用建议启用非交互安装（MiKTeX）避免缺包卡住
$env:MIKTEX_INSTALL_NONADMIN=1
$env:MIKTEX_NO_ADMIN=1

# 单次编译
xelatex -interaction=nonstopmode -halt-on-error report.tex

# 为确保目录/引用正确，可再编译一次
xelatex -interaction=nonstopmode -halt-on-error report.tex
```

生成的 PDF 为 `report.pdf`。

## 常见问题
- 图片路径：文中使用相对路径 `image/henan.png`、`image/1.png`、`image/2.png`、`image/code.png`。请确认这些文件与 `report.tex` 的相对位置正确（`image/` 与 `report.tex` 同级）。
- 缺少宏包：如果提示缺少 `ctex` 或其他宏包，请在 MiKTeX 弹窗允许安装，或提前在包管理器中安装。
- 字体问题：XeLaTeX 依赖系统中文字体，通常 Windows 自带即可；若报字体错误，更新 TeX 发行版或安装常用中文字体。

## 目录结构
```
latex/
  ├─ report.tex
  ├─ README.md
  └─ image/
      ├─ henan.png
      ├─ 1.png
      ├─ 2.png
      └─ code.png
```

## 说明
- 文档类为 `ctexart`，已开启超链接、页眉页脚、图表标题等设置。
- 若学校有固定模板，可在 `report.tex` 中替换对应的版式与样式。