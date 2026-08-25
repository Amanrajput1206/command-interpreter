#pragma once

#include <stdexcept>
#include <string>
#include <vector>

struct Redirection {
    enum class Type { Input, Output, Append };
    Type type;
    std::string target;
};

struct Stage {
    std::vector<std::string> argv;
    std::vector<Redirection> redirs;  // in encounter order
};

struct Pipeline {
    std::vector<Stage> stages;
};

std::vector<std::string> tokenize(const std::string& line);
Pipeline parsePipeline(const std::vector<std::string>& tokens);  // throws std::runtime_error on malformed input
