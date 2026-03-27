# 实验报告编译说明

本报告使用 XeLaTeX（ctexart 文档类），每页居中水印为 `image/henan.png`，并在文中插入 `image/1.png` 与 `image/2.png`。

## 目录结构

```
latex/
├─ image/
│  ├─ 1.png      # Proteus 仿真界面
│  ├─ 2.png      # Keil 代码界面
│  └─ henan.png  # 河南大学 logo 作为水印
└─ report/
   └─ report.tex
```

## Windows（PowerShell）编译

请先安装 MiKTeX 或 TeX Live，并确保 `xelatex` 可用。

```powershell
cd "c:\Users\Edward\Desktop\第九次作业 简易计算器\latex\report"
xelatex -interaction=nonstopmode report.tex; xelatex -interaction=nonstopmode report.tex
```

生成的 `report.pdf` 即为最终实验报告。

## 注意
- 图片路径已在 `report.tex` 中通过 `\graphicspath{{../image/}}` 设置，无需修改。
- 若水印过深/过浅，可在 `report.tex` 中调整 `\backgroundsetup{ opacity=... }` 的数值（如 0.05–0.12）。
- 仅在正文适当位置插入图片，不含完整代码，仅基于代码实现进行说明与分析。