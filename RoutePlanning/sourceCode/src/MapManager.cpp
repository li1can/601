#include "../include/MapManager.h"
#include <queue>

using namespace std;

MapManager::MapManager() {
    rawMap.resize(W, vector<vector<int>>(H, vector<int>(D, 0)));
}

void MapManager::initDefaultObstacles() {
}

vector<vector<vector<int>>> MapManager::createInflatedMap(int bodySize) {
    auto inflated = rawMap;

    struct GridPoint {
        int x, y, z;
    };

    queue<GridPoint> q;
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            for (int z = 0; z < D; ++z) {
                if (rawMap[x][y][z] == 1) {
                    q.push({ x, y, z });
                }
            }
        }
    }

    int dx[6] = { 1, -1, 0, 0, 0, 0 };
    int dy[6] = { 0, 0, 1, -1, 0, 0 };
    int dz[6] = { 0, 0, 0, 0, 1, -1 };

    int currentLayerDist = 0;

    while (!q.empty()) {
        if (currentLayerDist >= bodySize) break;

        int levelSize = q.size();
        while (levelSize--) {
            GridPoint curr = q.front();
            q.pop();

            for (int i = 0; i < 6; ++i) {
                int nx = curr.x + dx[i];
                int ny = curr.y + dy[i];
                int nz = curr.z + dz[i];

                if (nx < 0 || nx >= W || ny < 0 || ny >= H || nz < 0 || nz >= D)
                    continue;
                if (inflated[nx][ny][nz] == 0) {
                    inflated[nx][ny][nz] = 1;
                    q.push({ nx, ny, nz });
                }
            }
        }
        currentLayerDist++;
    }

    return inflated;
}


bool MapManager::isValid(int x, int y, int z, const vector<vector<vector<int>>>& map) {
    if (x < 0 || x >= W || y < 0 || y >= H || z < 0 || z >= D) return false;

    return map[x][y][z] == 0;
}

bool MapManager::checkLineCollision(const RRTNode& start, const RRTNode& end, const vector<vector<vector<int>>>& map) {
    double dist = getNodeDist(start, end);

    int steps = static_cast<int>(dist);

    if (steps == 0) return true;

    double dlat = (end.lat - start.lat) / steps;
    double dlon = (end.lon - start.lon) / steps;
    double dalt = (end.alt - start.alt) / steps;

    double clat = start.lat;
    double clon = start.lon;
    double calt = start.alt;

    for (int i = 0; i <= steps; ++i) {
        if (!isValid(static_cast<int>(clat), static_cast<int>(clon), static_cast<int>(calt), map)) {
            return false;
        }
        clat += dlat;
        clon += dlon;
        calt += dalt;
    }

    return true;
}


const std::vector<std::vector<std::vector<int>>>& MapManager::getRawMap() const {
    return rawMap;
}


std::vector<RRTNode> MapManager::getObstacleNodes() const {
    std::vector<RRTNode> obstacles;
    for (int x = 0; x < W; ++x) {
        for (int y = 0; y < H; ++y) {
            for (int z = 0; z < D; ++z) {
                if (rawMap[x][y][z] == 1) {
                    obstacles.push_back(RRTNode::create((double)x, (double)y, (double)z));
                }
            }
        }
    }
    return obstacles;
}
