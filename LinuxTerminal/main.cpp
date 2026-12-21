#include "Shell.h"
#include <iostream>

int main() {
    Shell shell;
    std::cout << "Virtual Linux Shell (C++17)\nType 'help' for commands, 'exit' to quit.\n";
    shell.run(std::cin, std::cout, std::cerr, true);
    return 0;
}
