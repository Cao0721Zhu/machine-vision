#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

// ============================================================
//  练习 3：Canny 轮廓识别 + 只标注长边
//
//  流程：
//  1) 尺度归一（长边放大/缩到 450~900），保证小图也能稳定找线
//  2) 灰度 -> 高斯去噪 -> Canny 得到边缘图，单独开一个 "canny" 窗口显示
//  3) 轮廓识别：Otsu 二值化 -> 形态学接断点 -> findContours 取最大外轮廓
//  4) 在边缘图上做概率霍夫变换找直线段，再把共线的碎段合并
//  5) 用外轮廓筛掉内部结构（中间矩形窗口、小圆孔），
//     再按长度只保留"长边"，最后延长成贯穿整幅图的黄线
// ============================================================

struct Seg { cv::Point2f a, b; };                       // 一条直边（起点、终点）

static double segLen(const Seg& s) { return cv::norm(s.b - s.a); }

// 把线段 (p1,p2) 并入已有直边 g；判定共线则写入 out 并返回 true
static bool mergeInto(const Seg& g, const cv::Point2f& p1, const cv::Point2f& p2,
                      double angTolDeg, double distTol, double gapTol, Seg& out)
{
    cv::Point2f d = g.b - g.a;
    const double L = cv::norm(d);
    if (L < 1e-6) return false;
    d /= (float)L;
    const cv::Point2f n(-d.y, d.x);                     // g 所在直线的单位法向

    if (std::abs((p1 - g.a).dot(n)) > distTol) return false;
    if (std::abs((p2 - g.a).dot(n)) > distTol) return false;

    cv::Point2f sd = p2 - p1;
    const double sl = cv::norm(sd);
    if (sl < 1e-6) return false;
    sd /= (float)sl;
    if (std::abs(sd.dot(d)) < std::cos(angTolDeg * CV_PI / 180.0)) return false;

    const double t1 = (p1 - g.a).dot(d), t2 = (p2 - g.a).dot(d);
    const double s0 = std::min(t1, t2), s1 = std::max(t1, t2);
    if (s0 > L + gapTol || s1 < -gapTol) return false;

    out.a = g.a + d * (float)std::min(0.0, s0);
    out.b = g.a + d * (float)std::max(L, s1);
    return true;
}

// 把一条短直边沿自身方向延长，裁剪到整幅图范围内（两端顶到图像边界）
static bool extendToImage(const Seg& s, const cv::Size& sz, cv::Point& p1, cv::Point& p2)
{
    cv::Point2f d = s.b - s.a;
    const double L = cv::norm(d);
    if (L < 1e-6) return false;
    d /= (float)L;
    const cv::Point2f m = (s.a + s.b) * 0.5f;
    const double k = std::max(sz.width, sz.height) * 2.0;   // 画得足够长，交给 clipLine 裁
    cv::Point q1(cvRound(m.x - d.x * k), cvRound(m.y - d.y * k));
    cv::Point q2(cvRound(m.x + d.x * k), cvRound(m.y + d.y * k));
    if (!cv::clipLine(sz, q1, q2)) return false;
    p1 = q1; p2 = q2;
    return p1 != p2;
}

int main(int argc, char** argv)
{
    const std::string path = (argc > 1) ? argv[1] : "1.png";
    cv::Mat src = cv::imread(path, cv::IMREAD_COLOR);
    if (src.empty()) { std::cerr << "无法读取图片: " << path << std::endl; return -1; }

    // ---------- 1. 尺度归一 ----------
    const int longSide = std::max(src.cols, src.rows);
    double s = 1.0;
    if (longSide < 450)      s = std::min(6.0, 450.0 / longSide);   // 小图放大
    else if (longSide > 900) s = 900.0 / longSide;                  // 大图缩小

    cv::Mat img;
    cv::resize(src, img, cv::Size(), s, s, s >= 1.0 ? cv::INTER_CUBIC : cv::INTER_AREA);
    const double W = std::max(img.cols, img.rows);      // 工作图长边，阈值都按它取比例

    cv::Mat gray;
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);

    // ---------- 2. 边缘图（Canny）----------
    cv::Mat blur, edges;
    cv::GaussianBlur(gray, blur, cv::Size(3, 3), 0);
    cv::Canny(blur, edges, 30, 90, 3);

    // ---------- 3. 轮廓识别：取物体最大外轮廓 ----------
    cv::Mat mask;
    cv::threshold(gray, mask, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    // 判断极性：整幅图最外一圈几乎全是"前景"，说明亮的是背景，要反色
    int borderOn = 0, borderAll = 0;
    for (int x = 0; x < mask.cols; ++x)
    {
        borderAll += 2;
        if (mask.at<uchar>(0, x)) ++borderOn;
        if (mask.at<uchar>(mask.rows - 1, x)) ++borderOn;
    }
    for (int y = 0; y < mask.rows; ++y)
    {
        borderAll += 2;
        if (mask.at<uchar>(y, 0)) ++borderOn;
        if (mask.at<uchar>(y, mask.cols - 1)) ++borderOn;
    }
    if (borderOn > 0.85 * borderAll || cv::countNonZero(mask) < 0.005 * mask.total())
        cv::bitwise_not(mask, mask);
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN,
                     cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3)));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE,
                     cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5)));

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
    std::vector<cv::Point> outline;                     // 物体外轮廓
    double bestArea = 0;
    for (const auto& c : contours)
    {
        const double a = cv::contourArea(c);
        if (a > bestArea) { bestArea = a; outline = c; }
    }
    const bool hasOutline = bestArea > 0.005 * img.cols * img.rows;   // 轮廓够大才可信

    // ---------- 4. 概率霍夫直线 + 合并共线碎段 ----------
    const double minLen = 0.069 * W;
    const double maxGap = 0.019 * W;
    std::vector<cv::Vec4i> raw;
    cv::HoughLinesP(edges, raw, 1.0, CV_PI / 360.0, (int)(0.093 * W), minLen, maxGap);

    const double distTol = 0.014 * W;                   // "同一条直线"的距离容差
    const double gapTol  = 0.140 * W;                   // 沿线方向的间隙容差
    std::vector<Seg> segs;
    for (const auto& l : raw)
    {
        const cv::Point2f p1((float)l[0], (float)l[1]), p2((float)l[2], (float)l[3]);
        bool merged = false;
        for (auto& g : segs)
        {
            Seg m;
            if (mergeInto(g, p1, p2, 5.0, distTol, gapTol, m)) { g = m; merged = true; break; }
        }
        if (!merged) segs.push_back({ p1, p2 });
    }
    for (int iter = 0; iter < 8; ++iter)                // 再收敛几轮，消掉互相重叠的组
    {
        bool changed = false;
        for (size_t i = 0; i < segs.size() && !changed; ++i)
            for (size_t j = i + 1; j < segs.size(); ++j)
            {
                Seg m;
                if (mergeInto(segs[i], segs[j].a, segs[j].b, 5.0, distTol, gapTol, m))
                {
                    segs[i] = m;
                    segs.erase(segs.begin() + (long)j);
                    changed = true;
                    break;
                }
            }
        if (!changed) break;
    }

    // ---------- 5. 用外轮廓筛掉内部结构，再只留长边 ----------
    const double onOutlineTol = 0.012 * W;              // 端点离外轮廓多近算"在外形上"
    std::vector<Seg> onOutline;
    for (const auto& g : segs)
    {
        if (segLen(g) < minLen) continue;
        if (hasOutline)
        {
            // 两个端点都必须落在外轮廓上；中间矩形窗口、圆孔的边都在轮廓内部，会被剔除
            const double d1 = std::abs(cv::pointPolygonTest(outline, g.a, true));
            const double d2 = std::abs(cv::pointPolygonTest(outline, g.b, true));
            if (d1 > onOutlineTol || d2 > onOutlineTol) continue;
        }
        onOutline.push_back(g);
    }
    if (onOutline.empty()) onOutline = segs;            // 轮廓不可靠时退回不过滤

    // 只保留"长边"：长度不小于最长边的 55%（短边、碎边全丢掉）
    double maxLen = 0;
    for (const auto& g : onOutline) maxLen = std::max(maxLen, segLen(g));
    std::vector<Seg> keep;
    for (const auto& g : onOutline)
        if (segLen(g) >= 0.55 * maxLen) keep.push_back(g);
    std::sort(keep.begin(), keep.end(), [](const Seg& x, const Seg& y) { return segLen(x) > segLen(y); });

    // ---------- 6. 绘制：延长成贯穿图幅的黄线 ----------
    cv::Mat result = img.clone();
    const cv::Scalar YELLOW(0, 255, 255);
    const int thick = std::max(1, (int)std::round(W / 300.0));
    std::vector<Seg> drawn;
    for (const auto& e : keep)
    {
        cv::Point p1, p2;
        if (!extendToImage(e, result.size(), p1, p2)) continue;
        cv::line(result, p1, p2, YELLOW, thick, cv::LINE_AA);
        drawn.push_back({ cv::Point2f((float)p1.x, (float)p1.y), cv::Point2f((float)p2.x, (float)p2.y) });
    }

    // ---------- 7. 保存 + 显示 ----------
    const size_t dot = path.find_last_of('.');
    const std::string base = (dot == std::string::npos) ? path : path.substr(0, dot);
    cv::imwrite(base + "_canny.png", edges);
    cv::imwrite(base + "_result.png", result);

    std::cout << "轮廓识别: " << (hasOutline ? "成功" : "失败，已关闭轮廓过滤")
              << "，外轮廓面积 " << bestArea << " px" << std::endl;
    std::cout << "直边 " << segs.size() << " 组，落在外轮廓上 " << onOutline.size()
              << " 条，保留长边 " << drawn.size() << " 条" << std::endl;
    for (size_t i = 0; i < drawn.size(); ++i)
    {
        const double ang = std::atan2(drawn[i].b.y - drawn[i].a.y, drawn[i].b.x - drawn[i].a.x) * 180.0 / CV_PI;
        std::cout << "  " << i + 1 << ". 长 " << segLen(drawn[i]) << " px, 倾角 " << ang << " 度" << std::endl;
    }
    std::cout << "已保存: " << base << "_canny.png / " << base << "_result.png" << std::endl;

    // 两个窗口：左边 canny 边缘图，右边只标长边的结果
    cv::imshow("canny", edges);
    cv::imshow("1", result);
    cv::waitKey(0);
    cv::destroyAllWindows();
    return 0;
}
