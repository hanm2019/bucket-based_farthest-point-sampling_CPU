#include "KDLineTree.h"
#include "KDTree.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

using Cloud = std::vector<Point>;

// Independent full scan in original index order, including all-zero rounds.
static std::vector<int> dense_fps(const Cloud &points, int count) {
    std::vector<float> distances(points.size(), std::numeric_limits<float>::infinity());
    std::vector<int> result(1, 0);
    for (int step = 1; step < count; ++step) {
        const Point &q = points[result.back()];
        int best = 0;
        for (int i = 0; i < static_cast<int>(points.size()); ++i) {
            const float x = points[i][0] - q[0];
            const float y = points[i][1] - q[1];
            const float z = points[i][2] - q[2];
            distances[i] = std::min(distances[i], x*x + y*y + z*z);
            if (distances[i] > distances[best]) best = i;
        }
        result.push_back(best);
    }
    return result;
}

static bool check(const Cloud &input, int count) {
    const auto expected = dense_fps(input, count);
    for (int height : {-1, 3, 6, 7, 10}) {
        Cloud data = input, output(count);
        auto points = data.data();
        auto samples = output.data();
        KDTree full(points, data.size(), samples);
        KDLineTree line(points, data.size(), height, samples);
        KDTreeBase *tree = height < 0 ? static_cast<KDTreeBase *>(&full) : &line;
        tree->buildKDtree();
        tree->init(input.front());
        tree->sample(count);
        for (int step = 0; step < count; ++step) {
            const Point &want = input[expected[step]];
            const Point &got = output[step];
            if (got.id != want.id || got[0] != want[0] || got[1] != want[1] || got[2] != want[2]) {
                std::cerr << "N=" << input.size() << " height=" << height
                          << " step=" << step << " expected " << want << " got " << got << '\n';
                return false;
            }
        }
    }
    return true;
}

int main(int argc, char **argv) {
    const float init = Point::initial_distance();
    if (!check({{0,0,0,init,0}, {1,3,0,init,1}, {-1,3,0,init,2}, {-2,2,0,init,3}}, 3) ||
        !check({{0,0,0,init,0}, {40000,0,0,init,1}, {50000,0,0,init,2}}, 3) ||
        !check({{10,1,2,init,0}, {11,1,2,init,1}, {11,1,2,init,2}}, 3)) return 1;

    // Small integer grids create frequent ties and duplicate coordinates.
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> coord(-3, 3);
    for (int n = 1; n <= 128; ++n) {
        Cloud input;
        for (int i = 0; i < n; ++i) {
            const int x = coord(rng), y = coord(rng), z = coord(rng);
            input.emplace_back(x, y, z, init, i);
        }
        if (!check(input, n)) return 1;
    }

    if (argc != 2) return 1;
    std::ifstream file(argv[1]);
    Cloud input;
    float x, y, z;
    while (file >> x >> y >> z) input.emplace_back(x, y, z, init, input.size());
    if (input.size() != 49497) {
        std::cerr << "Expected the 49,497-point repository fixture at " << argv[1] << '\n';
        return 1;
    }
    return check(input, 16384) ? 0 : 1;
}
