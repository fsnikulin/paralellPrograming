#include <thread>
#include <vector>

#include "CycleTimer.h"

extern void mandelbrotSerial(float x0, float y0, float x1, float y1,
                             int width, int height, int startRow, int numRows,
                             int maxIterations, int output[]);

struct WorkerArgs {
    float x0, y0, x1, y1;
    int width, height, maxIterations;
    int* output;
    int id, count;
    bool cyclic;
    double* elapsed;
};

static void workerThreadStart(const WorkerArgs& args) {
    const double start = CycleTimer::currentSeconds();

    if (args.cyclic) {
        for (int row = args.id; row < args.height; row += args.count) {
            mandelbrotSerial(args.x0, args.y0, args.x1, args.y1, args.width,
                             args.height, row, 1, args.maxIterations, args.output);
        }
    } else {
        const int first = args.id * args.height / args.count;
        const int end = (args.id + 1) * args.height / args.count;
        mandelbrotSerial(args.x0, args.y0, args.x1, args.y1, args.width,
                         args.height, first, end - first, args.maxIterations, args.output);
    }

    *args.elapsed = CycleTimer::currentSeconds() - start;
}

void mandelbrotThread(int numThreads, float x0, float y0, float x1, float y1,
                      int width, int height, int maxIterations, int output[],
                      bool cyclic, double elapsed[]) {
    std::vector<std::thread> workers;
    workers.reserve(numThreads - 1);

    try {
        for (int id = 1; id < numThreads; ++id) {
            workers.emplace_back(workerThreadStart,
                                 WorkerArgs{x0, y0, x1, y1, width, height, maxIterations,
                                            output, id, numThreads, cyclic, &elapsed[id]});
        }
    } catch (...) {
        for (auto& worker : workers) {
            worker.join();
        }
        throw;
    }

    workerThreadStart({x0, y0, x1, y1, width, height, maxIterations,
                       output, 0, numThreads, cyclic, &elapsed[0]});
    for (auto& worker : workers) {
        worker.join();
    }
}
