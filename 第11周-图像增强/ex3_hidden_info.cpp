/*
 * 练习3：曝光不足图像的 gamma 矫正——找出隐藏信息（第十一周课堂练习）
 *
 * 问题：图中有一些字，由于曝光不足无法观察到，请使用 gamma 矫正，
 *       并设置合适参数，找出隐藏的信息。
 *
 * 思路：曝光不足的图像整体偏暗、像素集中在低灰度区。
 *       gamma < 1 的变换曲线会拉伸暗部、压缩亮部，使暗处细节变亮显现。
 *       通过滑杆动态调节 gamma，即可找到能看清隐藏文字的合适参数。
 *
 * 环境：C++ + OpenCV
 */
#include <opencv2/opencv.hpp>
#include <cmath>
#include <iostream>

using namespace cv;
using namespace std;

// 查表法实现 gamma 矫正（复用练习1的思路，效率更高）
Mat gammaTransform_LUT(const Mat& src, double gamma)
{
	CV_Assert(src.channels() == 3 && src.depth() == CV_8U);

	uchar Lut[256];
	for (int i = 0; i < 256; i++)
	{
		double intensity = i / 255.0;
		double output = pow(intensity, gamma);
		Lut[i] = (uchar)(output * 255 + 0.5);
	}

	Mat dst = src.clone();
	for (int i = 0; i < src.rows; i++)
	{
		Vec3b* row = dst.ptr<Vec3b>(i);
		for (int j = 0; j < src.cols; j++)
		{
			row[j][0] = Lut[row[j][0]];
			row[j][1] = Lut[row[j][1]];
			row[j][2] = Lut[row[j][2]];
		}
	}
	return dst;
}

// 滑杆回调函数：gamma 放大 100 倍传递（整数），实际值 = value / 100.0
static int gamma100 = 40;	// 默认 gamma = 0.40（适合暗部提亮）
static Mat g_src;

static void onGammaTrackbar(int, void*)
{
	double gamma = gamma100 / 100.0;
	Mat dst = gammaTransform_LUT(g_src, gamma);
	imshow("gamma矫正-寻找隐藏信息", dst);
}

int main(int argc, char** argv)
{
	string imagePath = (argc > 1) ? argv[1] : "D:/1A/dasanshang/1.jpg";

	g_src = imread(imagePath, IMREAD_COLOR);
	if (g_src.empty())
	{
		cout << "错误：无法读取图像，请检查路径是否正确！" << endl;
		return -1;
	}

	namedWindow("gamma矫正-寻找隐藏信息", WINDOW_AUTOSIZE);
	// 滑杆范围 10~300，对应 gamma 0.10~3.00
	createTrackbar("gamma x100", "gamma矫正-寻找隐藏信息", &gamma100, 300, onGammaTrackbar);
	onGammaTrackbar(0, 0);	// 初始化显示

	cout << "拖动滑杆调节 gamma（默认0.40）。gamma 越小暗部提亮越明显。" << endl;
	cout << "按任意键退出..." << endl;
	waitKey(0);
	destroyAllWindows();
	return 0;
}
