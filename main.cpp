#include <cstdio>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("Usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }
    std::printf("Would load ROM: %s (not implemented yet)\n", argv[1]);
    return 0;
}