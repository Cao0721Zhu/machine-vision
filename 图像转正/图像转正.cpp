#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <utility>

static cv::Vec3b backgroundColor(const cv::Mat& src)
{
    const int s = std::max(8, std::min(src.cols, src.rows) / 20);
    std::vector<cv::Rect> rects = {
        cv::Rect(0, 0, s, s),
        cv::Rect(src.cols - s, 0, s, s),
        cv::Rect(0, src.rows - s, s, s),
        cv::Rect(src.cols - s, src.rows - s, s, s)
    };
    std::vector<cv::Vec3b> px;
    for (const auto& r : rects)
        for (int y = 0; y < r.height; ++y)
            for (int x = 0; x < r.width; ++x)
                px.push_back(src.at<cv::Vec3b>(r.y + y, r.x + x));
    std::sort(px.begin(), px.end(), [](const cv::Vec3b& a, const cv::Vec3b& b) {
        return a[0] + a[1] + a[2] < b[0] + b[1] + b[2];
    });
    return px[px.size() / 2];
}

// 与背景色的差异图（三通道绝对差之和），Otsu 分出物体掩膜
static cv::Mat backgroundDistance(const cv::Mat& src, cv::Vec3b bg, cv::Mat& objectMask, double& otsuThr)
{
    cv::Mat srcf, d, dist, dist8;
    src.convertTo(srcf, CV_32F);
    cv::Mat bgf(src.size(), CV_32FC3, cv::Scalar(bg[0], bg[1], bg[2]));
    cv::absdiff(srcf, bgf, d);
    cv::transform(d, dist, cv::Mat::ones(1, 3, CV_32F));   // 三通道求和

    double mx = 0;
    cv::minMaxLoc(dist, nullptr, &mx);
    dist.convertTo(dist8, CV_8U, mx > 0 ? 255.0 / mx : 1.0);
    otsuThr = cv::threshold(dist8, objectMask, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    return dist8;
}

// 去掉"与画框相连的背景区块"，剩下的才是要转正的物体
static cv::Mat removeBackground(const cv::Mat& objectMask, const cv::Mat& dist8, double otsuThr)
{
    // 判背景时把阈值放宽一些，让桌面木纹、轻微反光也算背景，
    // 否则这些碎块会和物体粘连，把物体的轮廓撑到画框上
    cv::Mat bgLike;
    const double loose = std::min(255.0, 1.6 * otsuThr);
    cv::threshold(dist8, bgLike, loose, 255, cv::THRESH_BINARY_INV);

    cv::Mat labels, stats, cent;
    const int n = cv::connectedComponentsWithStats(bgLike, labels, stats, cent, 8, CV_32S);

    cv::Mat bgMask = cv::Mat::zeros(objectMask.size(), CV_8U);
    for (int i = 1; i < n; ++i)
    {
        const int x = stats.at<int>(i, cv::CC_STAT_LEFT);
        const int y = stats.at<int>(i, cv::CC_STAT_TOP);
        const int w = stats.at<int>(i, cv::CC_STAT_WIDTH);
        const int h = stats.at<int>(i, cv::CC_STAT_HEIGHT);
        if (x <= 0 || y <= 0 || x + w >= objectMask.cols || y + h >= objectMask.rows)
            bgMask.setTo(255, labels == i);
    }

    cv::Mat fg;
    cv::bitwise_and(objectMask, ~bgMask, fg);

    const int k = std::max(3, (int)std::lround(std::max(fg.cols, fg.rows) * 0.012) | 1);
    cv::morphologyEx(fg, fg, cv::MORPH_CLOSE,
                     cv::getStructuringElement(cv::MORPH_RECT, cv::Size(k, k)));
    cv::morphologyEx(fg, fg, cv::MORPH_OPEN,
                     cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3)));
    return fg;
}

// 用物体掩膜边界上的长直线求四个角点：
// 分别取"上下"两条近水平边和"左右"两条近垂直边，两两求交。
// 即使物体贴到画框、外轮廓沿画框走，物体自己的边线仍然是直线，依然可用。
static bool quadFromLines(const cv::Mat& mask, std::vector<cv::Point2f>& quad)
{
    cv::Mat edges;
    cv::Canny(mask, edges, 50, 150);

    // 抹掉画框附近一圈边：物体贴边时掩膜边界会沿画框走，形成假的"物体边"
    const int b = std::max(3, cvRound(0.01 * std::min(mask.cols, mask.rows)));
    if (edges.cols > 2 * b && edges.rows > 2 * b)
    {
        edges.rowRange(0, b).setTo(0);
        edges.rowRange(edges.rows - b, edges.rows).setTo(0);
        edges.colRange(0, b).setTo(0);
        edges.colRange(edges.cols - b, edges.cols).setTo(0);
    }

    std::vector<cv::Vec4i> raw;
    const double minLen = 0.15 * std::min(mask.cols, mask.rows);
    cv::HoughLinesP(edges, raw, 1, CV_PI / 180.0, 40, minLen, 10);
    if (raw.size() < 4) return false;

    struct Seg { cv::Point2f p, d; double off, len; };
    const cv::Point2f center(mask.cols / 2.0f, mask.rows / 2.0f);
    std::vector<Seg> hs, vs;

    for (const auto& l : raw)
    {
        cv::Point2f p1((float)l[0], (float)l[1]), p2((float)l[2], (float)l[3]);
        cv::Point2f d = p2 - p1;
        const double len = cv::norm(d);
        if (len < 1) continue;
        d /= len;

        double ang = std::atan2(d.y, d.x) * 180.0 / CV_PI;      // (-180, 180]
        while (ang > 90.0)  ang -= 180.0;
        while (ang <= -90.0) ang += 180.0;                       // 归一到 (-90, 90]

        const bool isH = std::abs(ang) < 45.0;
        // 方向统一：近水平的朝右，近垂直的朝下，这样法向符号才一致
        if (isH ? (d.x < 0) : (d.y < 0))
        {
            std::swap(p1, p2);
            d = -d;
            ang = -ang;
        }

        const cv::Point2f n(-d.y, d.x);                          // 单位法向
        Seg s{ p1, d, (p1 - center).dot(n), len };
        if (isH) hs.push_back(s);
        else     vs.push_back(s);
    }
    if (hs.size() < 2 || vs.size() < 2) return false;

    auto twoSides = [](std::vector<Seg>& g, Seg& s1, Seg& s2) {
        std::sort(g.begin(), g.end(), [](const Seg& a, const Seg& b) { return a.off < b.off; });
        s1 = g.front();
        s2 = g.back();
        return (s2.off - s1.off) > 0;
    };
    Seg h1, h2, v1, v2;
    if (!twoSides(hs, h1, h2) || !twoSides(vs, v1, v2)) return false;

    auto isect = [](const Seg& a, const Seg& b, cv::Point2f& out) {
        const double den = a.d.x * b.d.y - a.d.y * b.d.x;
        if (std::abs(den) < 1e-6) return false;
        const cv::Point2f r = b.p - a.p;
        const double t = (r.x * b.d.y - r.y * b.d.x) / den;
        out = a.p + t * a.d;
        return true;
    };

    std::vector<cv::Point2f> q(4);
    if (!isect(h1, v1, q[0]) || !isect(h1, v2, q[1]) ||
        !isect(h2, v2, q[2]) || !isect(h2, v1, q[3])) return false;

    // 上面四个交点的顺序取决于"哪条是左/右"，先按绕质心的角度排成环序
    cv::Point2f cen(0, 0);
    for (const auto& p : q) cen += p;
    cen *= 0.25f;
    std::sort(q.begin(), q.end(), [&cen](const cv::Point2f& a, const cv::Point2f& b) {
        return std::atan2(a.y - cen.y, a.x - cen.x) < std::atan2(b.y - cen.y, b.x - cen.x);
    });

    // 合理性检查：面积不能太小，也不能超出画面太多
    const double area = cv::contourArea(q);
    if (area < 0.05 * (double)mask.total()) return false;
    if (area > 1.30 * (double)mask.total()) return false;
    quad = q;
    return true;
}

// 四点排序：左上 / 右上 / 右下 / 左下
static std::vector<cv::Point2f> orderQuad(std::vector<cv::Point2f> p)
{
    std::sort(p.begin(), p.end(),
              [](const cv::Point2f& a, const cv::Point2f& b) { return a.x + a.y < b.x + b.y; });
    const cv::Point2f tl = p[0], br = p[3];
    const bool firstIsTR = (p[1].x - p[1].y) > (p[2].x - p[2].y);
    const cv::Point2f tr = firstIsTR ? p[1] : p[2];
    const cv::Point2f bl = firstIsTR ? p[2] : p[1];
    return { tl, tr, br, bl };
}

// 在凸包上搜索"正好 4 个角"的逼近结果
static bool findQuad(const std::vector<cv::Point>& contour, std::vector<cv::Point2f>& quad)
{
    std::vector<cv::Point> hull;
    cv::convexHull(contour, hull);
    if (hull.size() < 4) return false;

    const double peri = cv::arcLength(hull, true);
    const double hullArea = cv::contourArea(hull);
    for (double eps = 0.01; eps <= 0.08; eps += 0.01)
    {
        std::vector<cv::Point> ap;
        cv::approxPolyDP(hull, ap, eps * peri, true);
        if (ap.size() != 4 || !cv::isContourConvex(ap)) continue;
        if (cv::contourArea(ap) < 0.90 * hullArea) continue;
        quad.assign(ap.begin(), ap.end());
        return true;
    }
    return false;
}

// 透视变换：四边形 → 正面矩形
static cv::Mat warpQuad(const cv::Mat& src, std::vector<cv::Point2f> q)
{
    q = orderQuad(q);
    const double wTop = cv::norm(q[1] - q[0]), wBot = cv::norm(q[2] - q[3]);
    const double hLft = cv::norm(q[3] - q[0]), hRgt = cv::norm(q[2] - q[1]);
    const int W = std::max(1, cvRound(std::max(wTop, wBot)));
    const int H = std::max(1, cvRound(std::max(hLft, hRgt)));

    std::vector<cv::Point2f> dst = {
        cv::Point2f(0, 0), cv::Point2f((float)(W - 1), 0),
        cv::Point2f((float)(W - 1), (float)(H - 1)), cv::Point2f(0, (float)(H - 1))
    };
    cv::Mat out;
    cv::warpPerspective(src, out, cv::getPerspectiveTransform(q, dst), cv::Size(W, H),
                        cv::INTER_CUBIC, cv::BORDER_REPLICATE);
    return out;
}

// 用物体边界上的长直线估计整体倾角（按长度加权取中位数）
static bool dominantTilt(const cv::Mat& mask, double& angle)
{
    cv::Mat edges;
    cv::Canny(mask, edges, 50, 150);

    const int b = 2;                     // 抹掉画框附近的边，避免把画框当物体边
    if (edges.cols > 2 * b && edges.rows > 2 * b)
    {
        edges.rowRange(0, b).setTo(0);
        edges.rowRange(edges.rows - b, edges.rows).setTo(0);
        edges.colRange(0, b).setTo(0);
        edges.colRange(edges.cols - b, edges.cols).setTo(0);
    }

    std::vector<cv::Vec4i> lines;
    const double minLen = 0.20 * std::min(mask.cols, mask.rows);
    cv::HoughLinesP(edges, lines, 1, CV_PI / 180.0, 40, minLen, 10);
    if (lines.empty()) return false;

    std::vector<std::pair<double, double>> av;   // (倾角, 长度权重)
    for (const auto& l : lines)
    {
        const double dx = l[2] - l[0], dy = l[3] - l[1];
        double a = std::atan2(dy, dx) * 180.0 / CV_PI;
        while (a > 45.0)   a -= 90.0;
        while (a <= -45.0) a += 90.0;
        av.push_back({ a, std::hypot(dx, dy) });
    }
    std::sort(av.begin(), av.end());

    double total = 0, acc = 0;
    for (const auto& p : av) total += p.second;
    for (const auto& p : av)
    {
        acc += p.second;
        if (acc >= total / 2.0) { angle = p.first; return true; }
    }
    return false;
}

// 按倾角旋转，再按旋转后内容的外接框裁切
static cv::Mat rotateUpright(const cv::Mat& src, const cv::Mat& mask, double angle)
{
    const double diag = std::sqrt((double)src.cols * src.cols + (double)src.rows * src.rows);
    const cv::Size canvas(cvRound(diag), cvRound(diag));
    cv::Mat M = cv::getRotationMatrix2D(cv::Point2f(src.cols / 2.0f, src.rows / 2.0f), angle, 1.0);
    M.at<double>(0, 2) += (canvas.width  - src.cols) / 2.0;
    M.at<double>(1, 2) += (canvas.height - src.rows) / 2.0;

    cv::Mat rot;
    cv::warpAffine(src, rot, M, canvas, cv::INTER_CUBIC, cv::BORDER_CONSTANT, cv::Scalar::all(255));

    cv::Mat m;
    cv::warpAffine(mask, m, M, canvas, cv::INTER_NEAREST, cv::BORDER_CONSTANT, cv::Scalar(0));
    cv::Rect box = cv::boundingRect(m);
    if (box.width < 2 || box.height < 2) return rot;
    return rot(box).clone();
}

// 生成预览：左原图、右结果，等比缩放到统一高度
static cv::Mat previewPair(const cv::Mat& src, const cv::Mat& dst)
{
    if (src.empty()) return dst.clone();

    const int targetH = 620;
    auto fit = [targetH](const cv::Mat& m)
    {
        const double s = std::min(1.0, (double)targetH / m.rows);
        cv::Mat r;
        cv::resize(m, r, cv::Size(), s, s, cv::INTER_AREA);
        return r;
    };

    const cv::Mat A = fit(src);
    const cv::Mat B = fit(dst);
    const int gap = 10;

    cv::Mat canvas(std::max(A.rows, B.rows), A.cols + gap + B.cols, CV_8UC3,
                   cv::Scalar(24, 24, 24));
    A.copyTo(canvas(cv::Rect(0, 0, A.cols, A.rows)));
    B.copyTo(canvas(cv::Rect(A.cols + gap, 0, B.cols, B.rows)));
    return canvas;
}

// 处理单张图片：成功返回 true
static bool processOne(const std::string& path, const std::string& mode, cv::Mat& out)
{
    cv::Mat src = cv::imread(path, cv::IMREAD_COLOR);
    if (src.empty())
    {
        std::cerr << "  [失败] 无法读取图片: " << path
                  << "（确认文件存在；若用 VS 运行，工作目录应为工程目录）" << std::endl;
        return false;
    }

    // ---------- 1. 背景分离 ----------
    cv::Vec3b bg = backgroundColor(src);
    cv::Mat objectMask;
    double otsuThr = 0;
    cv::Mat dist8 = backgroundDistance(src, bg, objectMask, otsuThr);
    cv::Mat fg = removeBackground(objectMask, dist8, otsuThr);

    // ---------- 2. 最大物体 ----------
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(fg, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    if (contours.empty())
    {
        std::cerr << "  [失败] 未找到目标物体" << std::endl;
        return false;
    }

    size_t idx = 0;
    double maxA = 0;
    for (size_t i = 0; i < contours.size(); ++i)
    {
        const double a = cv::contourArea(contours[i]);
        if (a > maxA) { maxA = a; idx = i; }
    }

    // ---------- 3. 检测四角 ----------
    // 优先用边界直线求交（物体贴到画框时也成立），其次用凸包逼近
    std::vector<cv::Point2f> quad;
    bool quadOK = false;
    if (mode != "rotate")
    {
        quadOK = quadFromLines(fg, quad);
        if (!quadOK)
        {
            quadOK = findQuad(contours[idx], quad);
            if (quadOK)
            {
                // 四边形几乎占满整幅图 → 其实是画框的四角，不可用
                if (cv::contourArea(quad) > 0.95 * (double)src.total()) quadOK = false;
            }
        }
    }

    // ---------- 4. 转正 ----------
    if (quadOK)
    {
        out = warpQuad(src, quad);
        std::cout << "  透视校正（四点）: " << out.cols << "x" << out.rows << std::endl;
    }
    else
    {
        // 旋转校正直接用物体掩膜本身：最大轮廓可能是沿画框走的外轮廓，
        // 填充它会盖满全图，反而丢掉物体自己的直线边
        double angle = 0;
        if (dominantTilt(fg, angle))
        {
            out = rotateUpright(src, fg, angle);
            std::cout << "  旋转校正: 倾角 " << angle << " 度, " << out.cols << "x" << out.rows << std::endl;
        }
        else
        {
            out = src.clone();
            std::cout << "  未检测到稳定方向，原样输出" << std::endl;
        }
    }

    // ---------- 5. 保存 ----------
    const size_t dot = path.find_last_of('.');
    std::string outPath = (dot == std::string::npos ? path : path.substr(0, dot)) + "_upright.png";
    cv::imwrite(outPath, out);
    std::cout << "  已保存: " << outPath << std::endl;
    return true;
}

int main(int argc, char** argv)
{
    // 用法: 图像转正.exe [图片...] [--quad | --rotate]
    // 不给图片参数时，默认依次处理工程目录下的 1.png 和 2.png
    std::string mode = "auto";
    std::vector<std::string> inputs;

    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--quad")        mode = "quad";
        else if (a == "--rotate") mode = "rotate";
        else if (!a.empty() && a[0] == '-') continue;
        else inputs.push_back(a);
    }

    if (inputs.empty())
    {
        const char* defs[] = { "1.png", "2.png" };
        for (const char* d : defs)
        {
            std::ifstream f(d);
            if (f.good()) inputs.push_back(d);
        }
        if (inputs.empty()) inputs.push_back("1.png");
    }

    std::vector<std::pair<std::string, cv::Mat>> done;
    for (const auto& p : inputs)
    {
        std::cout << "[处理] " << p << std::endl;
        cv::Mat out;
        if (processOne(p, mode, out)) done.emplace_back(p, out);
    }

    if (done.empty())
    {
        std::cerr << "没有图片被成功处理" << std::endl;
        return -1;
    }

    // 预览：每张图一个窗口，左原图、右结果
    for (size_t i = 0; i < done.size(); ++i)
    {
        const cv::Mat src = cv::imread(done[i].first, cv::IMREAD_COLOR);
        cv::imshow("src | upright  #" + std::to_string(i + 1), previewPair(src, done[i].second));
    }

    std::cout << "按任意键关闭预览窗口..." << std::endl;
    cv::waitKey(0);
    cv::destroyAllWindows();
    return 0;
}
