#include <stdio.h>
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <getopt.h>

#include "CycleTimer.h"

extern void mandelbrotSerial(
    float x0, float y0, float x1, float y1,
    int width, int height,
    int startRow, int numRows,
    int maxIterations,
    int output[]);

extern void mandelbrotThread(
    int numThreads,
    float x0, float y0, float x1, float y1,
    int width, int height,
    int maxIterations,
    int output[], bool cyclic, double elapsed[]);

extern void writePPMImage(
    int* data,
    int width, int height,
    const char *filename,
    int maxIterations);

void
scaleAndShift(float& x0, float& x1, float& y0, float& y1,
              float scale,
              float shiftX, float shiftY)
{

    x0 *= scale;
    x1 *= scale;
    y0 *= scale;
    y1 *= scale;
    x0 += shiftX;
    x1 += shiftX;
    y0 += shiftY;
    y1 += shiftY;

}

void usage(const char* progname) {
    printf("Usage: %s [options]\n", progname);
    printf("Program Options:\n");
    printf("  -t  --threads <N>  Use N threads\n");
    printf("  -v  --view <INT>   Use specified view settings\n");
    printf("  -s  --schedule <block|cyclic>  Row assignment (default: cyclic)\n");
    printf("      --no-images  Skip writing PPM files\n");
    printf("  -?  --help         This message\n");
}

bool verifyResult (int *gold, int *result, int width, int height) {

    int i, j;

    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j++) {
            if (gold[i * width + j] != result[i * width + j]) {
                printf ("Mismatch : [%d][%d], Expected : %d, Actual : %d\n",
                            i, j, gold[i * width + j], result[i * width + j]);
                return 0;
            }
        }
    }

    return 1;
}

static int parseInteger(const char* value, int maximum) {
    char* end;
    errno = 0;
    const long parsed = std::strtol(value, &end, 10);
    if (errno || end == value || *end != '\0' || parsed < 1 || parsed > maximum) {
        return 0;
    }
    return static_cast<int>(parsed);
}

int main(int argc, char** argv) {

    const unsigned int width = 1600;
    const unsigned int height = 1200;
    const int maxIterations = 256;
    int numThreads = 2;
    bool cyclic = true;
    bool writeImages = true;

    float x0 = -2;
    float x1 = 1;
    float y0 = -1;
    float y1 = 1;

    // parse commandline options ////////////////////////////////////////////
    int opt;
    static struct option long_options[] = {
        {"threads", 1, 0, 't'},
        {"view", 1, 0, 'v'},
        {"schedule", 1, 0, 's'},
        {"no-images", 0, 0, 'n'},
        {"help", 0, 0, '?'},
        {0 ,0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "t:v:s:n?", long_options, NULL)) != EOF) {

        switch (opt) {
        case 't':
        {
            numThreads = parseInteger(optarg, 32);
            if (!numThreads) {
                fprintf(stderr, "Thread count must be between 1 and 32\n");
                return 1;
            }
            break;
        }
        case 's':
            if (strcmp(optarg, "block") == 0) {
                cyclic = false;
            } else if (strcmp(optarg, "cyclic") == 0) {
                cyclic = true;
            } else {
                fprintf(stderr, "Schedule must be block or cyclic\n");
                return 1;
            }
            break;
        case 'n':
            writeImages = false;
            break;
        case 'v':
        {
            int viewIndex = parseInteger(optarg, 2);
            // change view settings
            if (viewIndex == 2) {
                float scaleValue = .015f;
                float shiftX = -.986f;
                float shiftY = .30f;
                scaleAndShift(x0, x1, y0, y1, scaleValue, shiftX, shiftY);
            } else if (viewIndex != 1) {
                fprintf(stderr, "Invalid view index\n");
                return 1;
            }
            break;
        }
        case '?':
        default:
            usage(argv[0]);
            return 1;
        }
    }
    if (optind < argc) {
        usage(argv[0]);
        return 1;
    }


    std::vector<int> serial(width * height);
    int* output_serial = serial.data();
    std::vector<int> parallel(width * height);
    int* output_thread = parallel.data();

    //
    // Run the serial implementation.  Run the code five times and
    // take the minimum to get a good estimate.
    //

    double minSerial = 1e30;
    for (int i = 0; i < 5; ++i) {
       memset(output_serial, 0, width * height * sizeof(int));
        double startTime = CycleTimer::currentSeconds();
        mandelbrotSerial(x0, y0, x1, y1, width, height, 0, height, maxIterations, output_serial);
        double endTime = CycleTimer::currentSeconds();
        minSerial = std::min(minSerial, endTime - startTime);
    }

    printf("[mandelbrot serial]:\t\t[%.3f] ms\n", minSerial * 1000);


    //
    // Run the threaded version
    //

    double minThread = 1e30;
    std::vector<double> elapsed(numThreads), bestElapsed(numThreads);
    for (int i = 0; i < 5; ++i) {
      std::fill(parallel.begin(), parallel.end(), -1);
        double startTime = CycleTimer::currentSeconds();
        mandelbrotThread(numThreads, x0, y0, x1, y1, width, height, maxIterations, output_thread, cyclic, elapsed.data());
        double endTime = CycleTimer::currentSeconds();
        if (endTime - startTime < minThread) {
          minThread = endTime - startTime;
          bestElapsed = elapsed;
      }
    }

    printf("[mandelbrot thread]:\t\t[%.3f] ms\n", minThread * 1000);


    if (! verifyResult (output_serial, output_thread, width, height)) {
        printf ("Error : Output from threads does not match serial output\n");

        return 1;
    }

    // compute speedup
    printf("\t\t\t\t(%.2fx speedup from %d threads)\n", minSerial/minThread, numThreads);

    printf("Worker times (ms):");
    for (double seconds : bestElapsed) {
        printf(" %.3f", seconds * 1000);
    }
    puts("");

    if (writeImages) {
        writePPMImage(output_serial, width, height, "mandelbrot-serial.ppm", maxIterations);
        writePPMImage(output_thread, width, height, "mandelbrot-thread.ppm", maxIterations);
    }

    return 0;
}
