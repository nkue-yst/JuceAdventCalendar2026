// SPDX-License-Identifier: MIT
#include <iostream>
int renderPulseProof(const char* outputDirectory);

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: PulseEditorProbe <output-directory>\n";
        return 2;
    }
    return renderPulseProof(argv[1]);
}
