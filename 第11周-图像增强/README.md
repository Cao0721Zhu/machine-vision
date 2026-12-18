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

针对曝光不足、暗部文字不可见的图像，用 gamma 矫正（`gamma < 1`）拉伸暗部。带滑杆可动态调节 gamma（0.10~3.00，默认 0.40）以找到能看清隐藏文字的参数。

## 编译与运行

环境：C++ + OpenCV（本机示例为 VS2015 + OpenCV 4.6.0）。

1. 用 Visual Studio 新建空项目，配置 OpenCV 的包含目录、库目录与链接库。
2. 将对应 `.cpp` 添加到项目源文件并编译。
3. 把待处理图片放到指定路径，或将图片拖到生成的 exe 上：

```bash
ex1_gamma_correction.exe 你的图片.jpg
```

> 说明：源文件采用 UTF-8 with BOM 编码、CRLF 换行，避免 MSVC 在中文 Windows 下出现编码报错。
