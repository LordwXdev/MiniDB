#include <iostream>
#include <string>

int main() {
    std::cout << "minidb v0.1\n";

    std::string line;

    while (true) {
        std::cout << "minidb> " << std::flush;

        if (!std::getline(std::cin, line)) {
            std::cout << "\nbye\n";
            break;
        }

        if (line.empty()) {
            continue;
        }

        if (line == "EXIT") {
            std::cout << "bye\n";
            break;
        }

        std::cout << "you typed: " << line << "\n";
    }

    return 0;
}