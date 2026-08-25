#include <iostream>
#include <string>
#include <vector>

#include "executor.h"
#include "parser.h"

namespace {

void printPrompt() {
    std::cout << "mysh$ " << std::flush;
}

}  // namespace

int main() {
    while (true) {
        printPrompt();

        std::string line;
        if (!std::getline(std::cin, line)) break;  // EOF (Ctrl+D) -> clean exit

        if (line.find_first_not_of(" \t") == std::string::npos) continue;

        std::vector<std::string> tokens;
        Pipeline pipeline;
        try {
            tokens = tokenize(line);
            if (tokens.empty()) continue;
            pipeline = parsePipeline(tokens);
        } catch (const std::runtime_error& e) {
            std::cerr << "parse error: " << e.what() << "\n";
            continue;
        }

        executePipeline(pipeline);  // builtin check happens inside, at the top, before any fork()
    }

    return 0;
}
