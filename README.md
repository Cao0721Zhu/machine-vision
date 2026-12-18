# 机器视觉

基于 OpenCV（C++）的机器视觉课堂练习

## 目录结构

```
机器视觉/
├── 回形针计数/        回形针计数.cpp    + 1.png + count_result.png
├── 硬币计数/          硬币计数.cpp      + 2.png + coin_result.png
├── 完整圆孔计数/      完整圆孔计数.cpp  + 3.png + hole_result.png
├── 图像转正/          图像转正.cpp      + 1.png / 2.png + *_upright.png
├── 轮廓标注/          轮廓标注.cpp      + 1.png + 1_canny.png / 1_result.png
└── 第11周-图像增强/   数字图像处理第十一周练习（3 个独立 VS 工程，详见其 README）
    ├── ex1_gamma.sln / ex2_histogram.sln / ex3_hidden.sln
    ├── ex1_gamma_correction.cpp / ex2_color_histogram_equalization.cpp / ex3_hidden_info.cpp
    └── test_normal.jpg / test_hidden.jpg
```

每个目录都是一份可以直接用 Visual Studio 打开的工程：`.slnx` 解决方案 + `.vcxproj` 项目 + `Opencv4.6.0.props` 属性表（OpenCV 路径需按本机调整）。

例外：`第11周-图像增强/` 使用 3 个独立的 `.sln`（VS2026 / v145），OpenCV 路径直接写在各 `.vcxproj` 中，无需属性表；三个练习各自双击对应 `.sln`、按 F5 即可运行，具体说明见该目录内的 `README.md`。

## 备注

- 源文件为 UTF-8 with BOM 编码，MSVC 才能正确解析其中的中文注释；
- 仓库不包含 `.vs/`、`x64/`、`Debug/`、`Release/` 等编译产物与中间文件。
