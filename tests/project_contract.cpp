#include <iostream>
#include "project_contract.h"

// One compact JSON fixture per line, prefixed with its target type.
int main() {
    std::string line;
    while (std::getline(std::cin, line)) {
        JsonDocument doc;
        bool valid = !deserializeJson(doc, line.c_str() + 1) &&
            ProjectContract::valid(doc, line[0] == 'L', line.size() - 1);
        std::cout << valid << '\n';
    }
}
