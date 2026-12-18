/*
 * 练习2：3 通道图像的直方图均衡化（数字图像处理 第十一周课堂练习）
 *
 * 问题：OpenCV 的 equalizeHist() 只能对单通道(灰度)图像做直方图均衡，
 *       本练习要求实现对 3 通道彩色图像的直方图均衡。
 *
 * 思路：用 split() 把彩色图像拆成 B、G、R 三个单通道，
 *       对每个通道分别调用 equalizeHist()，再用 merge() 合并回 3 通道彩色图。
 *
 * 环境：C++ + OpenCV
 */
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

// 对 3 通道彩色图像做直方图均衡
Mat equalizeHistColor(const Mat& src)
{
	CV_Assert(src.channels() == 3 && src.depth() == CV_8U);

	// 拆分为 B、G、R 三个单通道
	vector<Mat> channels;
	split(src, channels);

	// 对每个通道分别做直方图均衡
	for (size_t i = 0; i < channels.size(); i++)
	{
		equalizeHist(channels[i], channels[i]);
	}

	// 合并回 3 通道彩色图像
	Mat dst;
	merge(channels, dst);
	return dst;
}

int main(int argc, char** argv)
{
	string imagePath = (argc > 1) ? argv[1] : "D:/1A/dasanshang/1.jpg";

	Mat src = imread(imagePath, IMREAD_COLOR);
	if (src.empty())
	{
		cout << "错误：无法读取图像，请检查路径是否正确！" << endl;
		return -1;
	}

	Mat dst = equalizeHistColor(src);

	namedWindow("原图像", WINDOW_AUTOSIZE);
	imshow("原图像", src);
	namedWindow("3通道直方图均衡", WINDOW_AUTOSIZE);
	imshow("3通道直方图均衡", dst);

	// 附：查看均衡前后各通道直方图（可选）
	// 这里仅演示，可自行取消注释观察
	// IplImage 方式较旧，这里用 Mat 演示灰度直方图对比
	Mat gray;
	cvtColor(src, gray, COLOR_BGR2GRAY);
	Mat eqGray;
	equalizeHist(gray, eqGray);
	namedWindow("灰度均衡(参考)", WINDOW_AUTOSIZE);
	imshow("灰度均衡(参考)", eqGray);

	cout << "按任意键退出..." << endl;
	waitKey(0);
	destroyAllWindows();
	return 0;
}
