#pragma once

#ifdef NO_OPENCV
#include <string>
#include <vector>
#include "Common.h"

class Visualizer {
public:
    Visualizer(bool headless = false, const std::string& recordDir = "") {}
    void drawNode(double x, double y, double z, ColorRGB color, int size = 2) {}
    void drawLine(RRTNode n1, RRTNode n2, ColorRGB color, int thickness = 1, bool isDashed = false) {}
    void drawPath(const std::vector<RRTNode>& path, ColorRGB color) {}
    void drawCircle(RRTNode center, double radius, ColorRGB color, int thickness = 1, bool isDashed = false) {}
    void drawObstacles(const std::vector<std::vector<std::vector<int>>>& map, int sampleRate = 5) {}
    void clear() {}
    void show(int delay = 1) {}
    void drawText(const std::string& text, int x, int y, double scale = 0.5, ColorRGB color = ColorRGB(255, 255, 255)) {}
    void drawLegend() {}
};

#else
// --- Original OpenCV Enabled Version ---
#include <opencv2/opencv.hpp>
#include <vector>
#include "Common.h"

class Visualizer {
public:
    Visualizer(bool headless = false, const std::string& recordDir = "");

    void drawNode(double x, double y, double z, ColorRGB color, int size = 2);
    void drawLine(RRTNode n1, RRTNode n2, ColorRGB color, int thickness = 1, bool isDashed = false);
    void drawPath(const std::vector<RRTNode>& path, ColorRGB color);
    void drawCircle(RRTNode center, double radius, ColorRGB color, int thickness = 1, bool isDashed = false);

    void drawObstacles(const std::vector<std::vector<std::vector<int>>>& map, int sampleRate = 5);

    void clear();
    void show(int delay = 1);
    void drawText(const std::string& text, int x, int y, double scale = 0.5, ColorRGB color = ColorRGB(255, 255, 255));
    void drawLegend();

private:
    cv::Mat canvas;
    int viewW, viewH;
    bool headless;
    std::string recordDir;
    int frameCounter;
    int recordEvery;
    int recordMax;
};
#endif // NO_OPENCV
