#ifndef NO_OPENCV

#include "../include/Common.h"
#include "../include/MapManager.h"
#include "../include/Plane.h"
#include "../include/Visualizer.h"
#include <cmath>
#include <opencv2/highgui.hpp>

using namespace cv;

static Mat cachedBackground;
static bool isBackgroundCached = false;

static Scalar toCvScalar(const ColorRGB& color) {
    return Scalar(color.b, color.g, color.r);
}

void drawDashedLine(Mat& img, Point pt1, Point pt2, Scalar color, int thickness, int dashLength, int gapLength) {
    double dx = pt2.x - pt1.x;
    double dy = pt2.y - pt1.y;
    double length = hypot(dx, dy);
    double angle = atan2(dy, dx);
    int totalSegments = static_cast<int>(length / (dashLength + gapLength));
    for (int i = 0; i < totalSegments; i++) {
        double startPos = i * (dashLength + gapLength);
        double endPos = startPos + dashLength;
        if (endPos > length) endPos = length;
        Point startPt(static_cast<int>(pt1.x + startPos * cos(angle)), static_cast<int>(pt1.y + startPos * sin(angle)));
        Point endPt(static_cast<int>(pt1.x + endPos * cos(angle)), static_cast<int>(pt1.y + endPos * sin(angle)));
        line(img, startPt, endPt, color, thickness, LINE_AA);
    }
}

void drawDashedCircle(Mat& img, Point center, int radius, Scalar color, int thickness, int dashLength, int gapLength) {
    double circumference = 2 * 3.1415926 * radius;
    int totalSegments = static_cast<int>(circumference / (dashLength + gapLength));
    double angleStep = 2 * 3.1415926 / totalSegments;
    for (int i = 0; i < totalSegments; i++) {
        double startAngle = i * angleStep * 180.0 / 3.1415926;
        double endAngle = (startAngle + (dashLength / circumference) * 2 * 3.1415926) * 180.0 / 3.1415926;
        ellipse(img, center, Size(radius, radius), 0, startAngle, endAngle, color, thickness, LINE_AA);
    }
}

Visualizer::Visualizer(bool headless, const std::string& recordDir)
    : headless(headless), recordDir(recordDir), frameCounter(0), recordEvery(5), recordMax(600) {
    int mapW = 150;
    int mapH = 150;
    viewW = mapW * 3;
    viewH = mapH * 3;
    clear();
}

void Visualizer::clear() {
    if (isBackgroundCached && !cachedBackground.empty()) {
        canvas = cachedBackground.clone();
    }
    else {
        canvas = Mat(viewH, viewW * 3, CV_8UC3, Scalar(0, 0, 0));
        line(canvas, Point(viewW, 0), Point(viewW, viewH), Scalar(255, 255, 255));
        line(canvas, Point(viewW * 2, 0), Point(viewW * 2, viewH), Scalar(255, 255, 255));
        putText(canvas, "Top View (XY)", Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 255), 2);
        putText(canvas, "Front View (XZ)", Point(viewW + 10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 255), 2);
        putText(canvas, "Side View (YZ)", Point(viewW * 2 + 10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 255), 2);
    }
}

void Visualizer::drawNode(double lat, double lon, double alt, ColorRGB color, int size) {
    int scale = 3;
    int mapD = 150;
    Scalar cvColor = toCvScalar(color);
    circle(canvas, Point(static_cast<int>(lat * scale), static_cast<int>(lon * scale)), size, cvColor, -1);
    circle(canvas, Point(static_cast<int>(lat * scale + viewW), static_cast<int>((mapD - alt) * scale)), size, cvColor, -1);
    circle(canvas, Point(static_cast<int>(lon * scale + viewW * 2), static_cast<int>((mapD - alt) * scale)), size, cvColor, -1);
}

void Visualizer::drawLine(RRTNode n1, RRTNode n2, ColorRGB color, int thickness, bool isDashed) {
    int scale = 3;
    int mapD = 150;
    Scalar cvColor = toCvScalar(color);

    if (isDashed) {
        drawDashedLine(canvas, Point(static_cast<int>(n1.lat * scale), static_cast<int>(n1.lon * scale)),
            Point(static_cast<int>(n2.lat * scale), static_cast<int>(n2.lon * scale)), cvColor, thickness, 5, 5);

        drawDashedLine(canvas, Point(static_cast<int>(n1.lat * scale + viewW), static_cast<int>((mapD - n1.alt) * scale)),
            Point(static_cast<int>(n2.lat * scale + viewW), static_cast<int>((mapD - n2.alt) * scale)), cvColor, thickness, 5, 5);

        drawDashedLine(canvas, Point(static_cast<int>(n1.lon * scale + viewW * 2), static_cast<int>((mapD - n1.alt) * scale)),
            Point(static_cast<int>(n2.lon * scale + viewW * 2), static_cast<int>((mapD - n2.alt) * scale)), cvColor, thickness, 5, 5);
    }
    else {
        line(canvas, Point(static_cast<int>(n1.lat * scale), static_cast<int>(n1.lon * scale)),
            Point(static_cast<int>(n2.lat * scale), static_cast<int>(n2.lon * scale)), cvColor, thickness, LINE_AA);

        line(canvas, Point(static_cast<int>(n1.lat * scale + viewW), static_cast<int>((mapD - n1.alt) * scale)),
            Point(static_cast<int>(n2.lat * scale + viewW), static_cast<int>((mapD - n2.alt) * scale)), cvColor, thickness, LINE_AA);

        line(canvas, Point(static_cast<int>(n1.lon * scale + viewW * 2), static_cast<int>((mapD - n1.alt) * scale)),
            Point(static_cast<int>(n2.lon * scale + viewW * 2), static_cast<int>((mapD - n2.alt) * scale)), cvColor, thickness, LINE_AA);
    }
}

void Visualizer::drawCircle(RRTNode center, double radius, ColorRGB color, int thickness, bool isDashed) {
    int scale = 3;
    int mapD = 150;
    int pixelRadius = static_cast<int>(radius * scale);
    Scalar cvColor = toCvScalar(color);

    if (isDashed) {
        drawDashedCircle(canvas, Point(static_cast<int>(center.lat * scale), static_cast<int>(center.lon * scale)), pixelRadius, cvColor, thickness, 5, 5);
        drawDashedCircle(canvas, Point(static_cast<int>(center.lat * scale + viewW), static_cast<int>((mapD - center.alt) * scale)), pixelRadius, cvColor, thickness, 5, 5);
        drawDashedCircle(canvas, Point(static_cast<int>(center.lon * scale + viewW * 2), static_cast<int>((mapD - center.alt) * scale)), pixelRadius, cvColor, thickness, 5, 5);
    }
    else {
        circle(canvas, Point(static_cast<int>(center.lat * scale), static_cast<int>(center.lon * scale)), pixelRadius, cvColor, thickness, LINE_AA);
        circle(canvas, Point(static_cast<int>(center.lat * scale + viewW), static_cast<int>((mapD - center.alt) * scale)), pixelRadius, cvColor, thickness, LINE_AA);
        circle(canvas, Point(static_cast<int>(center.lon * scale + viewW * 2), static_cast<int>((mapD - center.alt) * scale)), pixelRadius, cvColor, thickness, LINE_AA);
    }
}

void Visualizer::drawPath(const std::vector<RRTNode>& path, ColorRGB color) {
    if (path.size() < 2) return;
    for (size_t i = 0; i < path.size() - 1; ++i) {
        drawLine(path[i], path[i + 1], color, 2);
    }
}

void Visualizer::drawObstacles(const std::vector<std::vector<std::vector<int>>>& map, int sampleRate) {
    if (isBackgroundCached) return;

    int W = static_cast<int>(map.size());
    int H = static_cast<int>(map[0].size());
    int D = static_cast<int>(map[0][0].size());
    int scale = 3;
    int mapD = 150;
    Scalar color = Scalar(80, 80, 80);
    int size = 1;

    for (int x = 0; x < W; x += sampleRate) {
        for (int y = 0; y < H; y += sampleRate) {
            for (int z = 0; z < D; z += sampleRate) {
                if (map[x][y][z] == 1) {
                    circle(canvas, Point(x * scale, y * scale), size, color, -1);
                    circle(canvas, Point(x * scale + viewW, (mapD - z) * scale), size, color, -1);
                    circle(canvas, Point(y * scale + viewW * 2, (mapD - z) * scale), size, color, -1);
                }
            }
        }
    }
    cachedBackground = canvas.clone();
    isBackgroundCached = true;
}

void Visualizer::show(int delay) {
    if (headless) {
        frameCounter++;
        if (!recordDir.empty() && (frameCounter % recordEvery == 0) && frameCounter <= recordMax) {
            char buf[256];
            sprintf_s(buf, sizeof(buf), "%s/frame_%05d.png", recordDir.c_str(), frameCounter);
            imwrite(buf, canvas);
        }
        return;
    } else {
        cv::imshow("RRT* Real-Time View", canvas);
        cv::waitKey(delay);
    }
}

void Visualizer::drawText(const std::string& text, int x, int y, double scale, ColorRGB color) {
    putText(canvas, text, cv::Point(x, y), FONT_HERSHEY_SIMPLEX, scale, toCvScalar(color), 1);
}

void Visualizer::drawLegend() {
    int pad = 10;
    int legendW = 250;
    int legendH = 120;
    int x0 = viewW * 3 - legendW - pad;
    int y0 = pad;
    rectangle(canvas, Point(x0 - 6, y0 - 6), Point(x0 + legendW + 6, y0 + legendH + 6), Scalar(40, 40, 40), FILLED);
    rectangle(canvas, Point(x0 - 6, y0 - 6), Point(x0 + legendW + 6, y0 + legendH + 6), Scalar(80, 80, 80), 1);
    int cx = x0 + 10;
    int cy = y0 + 16;
    int dy = 18;
    circle(canvas, Point(cx, cy), 4, Scalar(0, 255, 255), -1);
    putText(canvas, "Friend & Path", Point(cx + 14, cy + 4), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(200, 200, 200), 1);
    cy += dy;
    circle(canvas, Point(cx, cy), 4, Scalar(255, 0, 0), -1);
    putText(canvas, "Enemy", Point(cx + 14, cy + 4), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(200, 200, 200), 1);
    cy += dy;
    circle(canvas, Point(cx, cy), 4, Scalar(255, 255, 0), -1);
    putText(canvas, "UAV & Range", Point(cx + 14, cy + 4), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(200, 200, 200), 1);
    ellipse(canvas, Point(cx + 90, cy), Size(8, 8), 0, 0, 360, Scalar(200, 200, 0), 1, LINE_AA);
    cy += dy;
    circle(canvas, Point(cx, cy), 4, Scalar(255, 0, 255), -1);
    putText(canvas, "Recon & Range", Point(cx + 14, cy + 4), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(200, 200, 200), 1);
    ellipse(canvas, Point(cx + 110, cy), Size(8, 8), 0, 0, 360, Scalar(200, 0, 200), 1, LINE_AA);
    cy += dy;
    Point p1(cx, cy);
    Point p2(cx + 40, cy);
    drawDashedLine(canvas, p1, p2, Scalar(0, 255, 0), 1, 5, 5);
    putText(canvas, "Assignment", Point(cx + 50, cy + 4), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(200, 200, 200), 1);
}

#endif // NO_OPENCV
