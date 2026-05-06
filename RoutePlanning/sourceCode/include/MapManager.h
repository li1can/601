#pragma once
#include <vector>
#include <queue>
#include "Common.h"

class MapManager {
public:
    static const int W = 500;
    static const int H = 500;
    static const int D = 150;

    MapManager();

    void initDefaultObstacles();

    std::vector<std::vector<std::vector<int>>> createInflatedMap(int bodySize);

    static bool isValid(int x, int y, int z, const std::vector<std::vector<std::vector<int>>>& map);

    static bool checkLineCollision(const RRTNode& start, const RRTNode& end, const std::vector<std::vector<std::vector<int>>>& map);

    const std::vector<std::vector<std::vector<int>>>& getRawMap() const;

    std::vector<RRTNode> getObstacleNodes() const;

private:
    std::vector<std::vector<std::vector<int>>> rawMap;
};
