/*
 * 练习1：实现 gamma 矫正（数字图像处理 第十一周课堂练习）
 * 要求：对比两种实现方式
 *   方法A —— 逐像素遍历：对每个像素归一化到[0,1]，做 gamma 变换，再乘回255
 *   方法B —— 查表法(LUT)：先建立 256 大小的查询表 Lut[i]，再遍历像素直接查表
 *
 * gamma 变换公式： Output = Input^gamma   (Input 归一化到 [0,1])
 *   gamma < 1 ：提亮暗部（适合曝光不足的图像）
 *   gamma = 1 ：不变
 *   gamma > 1 ：压暗亮部
 *
 * 环境：C++ + OpenCV
 */
#include <opencv2/opencv.hpp>
#include <cmath>
#include <iostream>

using namespace cv;
using namespace std;

// ============ 方法A：逐像素遍历 ============
Mat gammaTransform_Naive(const Mat& src, double gamma)
{
	CV_Assert(src.channels() == 3 && src.depth() == CV_8U);

	Mat dst = src.clone();
	for (int i = 0; i < src.rows; i++)
	{
		Vec3b* row = dst.ptr<Vec3b>(i);
		for (int j = 0; j < src.cols; j++)
		{
			for (int c = 0; c < 3; c++)		// 对 B G R 三个通道分别处理
			{
				// 1. 像素值归一化到 [0,1]
				double intensity = row[j][c] / 255.0;
				// 2. gamma 变换：Output = Input^gamma
				double output = pow(intensity, gamma);
				// 3. 反归一化回 [0,255]
				row[j][c] = (uchar)(output * 255 + 0.5);
			}
		}
	}
	return dst;
}

// ============ 方法B：查表法 (Look-Up Table) ============
Mat gammaTransform_LUT(const Mat& src, double gamma)
{
	CV_Assert(src.channels() == 3 && src.depth() == CV_8U);

	// 建立查询表数组 Lut，size == 256
	uchar Lut[256];
	for (int i = 0; i < 256; i++)
	{
		// 1. 下标值归一化到 [0,1]
		double intensity = i / 255.0;
		// 2. gamma 变换
		double output = pow(intensity, gamma);
		// 3. Lut[i] = Output * 255
		Lut[i] = (uchar)(output * 255 + 0.5);
	}

	// 遍历所有像素：像素值作为下标，直接从 Lut 中读出变换后的值
	Mat dst = src.clone();
	for (int i = 0; i < src.rows; i++)
	{
		Vec3b* row = dst.ptr<Vec3b>(i);
		for (int j = 0; j < src.cols; j++)
		{
			row[j][0] = Lut[row[j][0]];		// B
			row[j][1] = Lut[row[j][1]];		// G
			row[j][2] = Lut[row[j][2]];		// R
		}
	}
	return dst;
}

int main(int argc, char** argv)
{
	// 修改为本地图像路径，也可在运行程序时把图片拖到 exe 上
	string imagePath = (argc > 1) ? argv[1] : "D:/1A/dasanshang/1.jpg";

	Mat src = imread(imagePath, IMREAD_COLOR);
	if (src.empty())
	{
		cout << "错误：无法读取图像，请检查路径是否正确！" << endl;
		return -1;
	}

	double gamma = 0.5;		// gamma 值，可自行调整（<1 提亮，>1 压暗）

	// 方法A：逐像素遍历
	Mat dstA = gammaTransform_Naive(src, gamma);
	// 方法B：查表法
	Mat dstB = gammaTransform_LUT(src, gamma);

	namedWindow("原图像", WINDOW_AUTOSIZE);
	imshow("原图像", src);
	namedWindow("gamma矫正-逐像素", WINDOW_AUTOSIZE);
	imshow("gamma矫正-逐像素", dstA);
	namedWindow("gamma矫正-查表法", WINDOW_AUTOSIZE);
	imshow("gamma矫正-查表法", dstB);

	cout << "两种方法结果应当一致。按任意键退出..." << endl;
	waitKey(0);
	destroyAllWindows();
	return 0;
}
