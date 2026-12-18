# 数字图像处理 · 第十一周课堂练习

《数字图像处理》第十一周课堂练习 C++ 作业（基于 OpenCV），李竹 / 杭州电子科技大学电子信息学院。

> PPT 中 gamma 变换公式处留空，本作业按标准 gamma 变换 `Output = Input^gamma`（Input 归一化到 [0,1]）补全实现。

## 练习1：实现 gamma 矫正（`ex1_gamma_correction.cpp`）

提供两种实现方式并对比：

- **逐像素遍历**：对每个像素归一化 → gamma 变换 → 乘回 255。
- **查表法（LUT）**：先建立大小为 256 的查询表 `Lut[i]`，再遍历像素直接查表（效率更高）。

gamma 变换曲线：`gamma < 1` 提亮暗部，`gamma > 1` 压暗亮部。

## 练习2：3 通道图像直方图均衡（`ex2_color_histogram_equalization.cpp`）

OpenCV 原生 `equalizeHist()` 只支持单通道。本实现用 `split()` 拆成 B/G/R 三通道，逐通道均衡后再 `merge()` 合并，从而支持 3 通道彩色图像。

## 练习3：gamma 矫正找出隐藏信息（`ex3_hidden_info.cpp`）

针对曝光不足、暗部文字不可见的图像，用 gamma 矫正（`gamma < 1`）拉伸暗部。带滑杆可动态调节 gamma（0.10~3.00，默认 **0.25**——对 `test_hidden.jpg` 这张 PPT 原图，右侧“李竹 老师 …级”水印在 gamma≈0.25 时清晰显现）。

`test_hidden.jpg` 即为 PPT 练习3的原始曝光不足照片（地铁站场景）。

## 目录结构

```
第11周-图像增强/
├── ex1_gamma.sln                        # 练习1 解决方案（gamma 矫正）
├── ex2_histogram.sln                    # 练习2 解决方案（三通道直方图均衡）
├── ex3_hidden.sln                       # 练习3 解决方案（找隐藏信息）
│
├── ex1_gamma_correction.cpp             # 练习1 源码
├── ex2_color_histogram_equalization.cpp # 练习2 源码
├── ex3_hidden_info.cpp                  # 练习3 源码
│
├── ex1_gamma/                           # 练习1 工程配置
│   ├── ex1_gamma.vcxproj
│   └── ex1_gamma.vcxproj.filters
├── ex2_histogram/                       # 练习2 工程配置
│   ├── ex2_histogram.vcxproj
│   └── ex2_histogram.vcxproj.filters
├── ex3_hidden/                          # 练习3 工程配置
│   ├── ex3_hidden.vcxproj
│   └── ex3_hidden.vcxproj.filters
│
├── test_normal.jpg                      # 普通测试图（练习1/2 使用）
├── test_hidden.jpg                      # 暗部藏字图（练习3 使用，PPT 原图）
│
├── gen_test_image.py                    # 测试图生成脚本
├── gen_vs_project.py                    # VS 工程生成脚本
├── split_sln.py                         # 合并 sln 拆分为 3 个独立 sln 的脚本
└── README.md                            # 本说明文档
```

> 三个 `.sln` 各自只含一个项目，通过 `..\xxx.cpp` 引用根目录的源码，源码与工程配置分离存放。

## 用 Visual Studio 打开（推荐）

三个独立解决方案（VS2026 / MSVC v145，均已配置好 OpenCV 4.6.0）：

| 双击打开 | 对应练习 | 默认测试图 |
|---|---|---|
| `ex1_gamma.sln` | 练习1 gamma 矫正 | `test_normal.jpg` |
| `ex2_histogram.sln` | 练习2 三通道直方图均衡 | `test_normal.jpg` |
| `ex3_hidden.sln` | 练习3 找隐藏信息 | `test_hidden.jpg` |

1. 双击对应的 `.sln` 用 Visual Studio 打开（每个工程只含一个项目）。
2. 选 `x64` 配置，按 **F5** 直接运行。
3. 工作目录已设为解决方案目录，默认读取对应测试图，无需额外配置图片路径。

OpenCV 路径（在 .vcxproj 中已配置，如换机器需相应修改）：
- 包含目录：`D:\OpenCV\opencv\build\include`
- 库目录：`D:\OpenCV\opencv\build\x64\vc15\lib`
- 链接库：`opencv_world460d.lib`（Debug）/ `opencv_world460.lib`（Release）
- 运行时 DLL：`opencv_world460.dll`（PostBuildEvent 自动复制到输出目录）

## 命令行运行

用 F5 在 IDE 中运行即可。若用命令行，程序在 `bin/Debug/` 下：

```bash
bin/Debug/ex1_gamma.exe     test_normal.jpg   # 练习1
bin/Debug/ex2_histogram.exe test_normal.jpg   # 练习2
bin/Debug/ex3_hidden.exe    test_hidden.jpg   # 练习3（暗部藏字）
```

> 说明：源文件采用 UTF-8 with BOM 编码、CRLF 换行，避免 MSVC 在中文 Windows 下出现编码报错。
