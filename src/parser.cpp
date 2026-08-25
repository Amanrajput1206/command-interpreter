#include "parser.h"

namespace {

bool isOperatorToken(const std::string& tok) {
    return tok == "|" || tok == "<" || tok == ">" || tok == ">>";
}

}  // namespace

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::string current;
    bool inToken = false;
    size_t i = 0;
    const size_t n = line.size();

    while (i < n) {
        char c = line[i];

        if (c == ' ' || c == '\t') {
            if (inToken) {
                tokens.push_back(current);
                current.clear();
                inToken = false;
            }
            i++;
            continue;
        }

        if (c == '\'' || c == '"') {
            char quote = c;
            i++;
            size_t start = i;
            while (i < n && line[i] != quote) i++;
            if (i >= n) {
                throw std::runtime_error("unterminated quote");
            }
            current += line.substr(start, i - start);
            inToken = true;
            i++;  // skip closing quote
            continue;
        }

        if (c == '|' || c == '<' || c == '>') {
            if (inToken) {
                tokens.push_back(current);
                current.clear();
                inToken = false;
            }
            if (c == '>' && i + 1 < n && line[i + 1] == '>') {
                tokens.push_back(">>");
                i += 2;
            } else {
                tokens.push_back(std::string(1, c));
                i++;
            }
            continue;
        }

        current += c;
        inToken = true;
        i++;
    }

    if (inToken) {
        tokens.push_back(current);
    }

    return tokens;
}

Pipeline parsePipeline(const std::vector<std::string>& tokens) {
    Pipeline pipeline;
    Stage current;

    for (size_t i = 0; i < tokens.size(); i++) {
        const std::string& tok = tokens[i];

        if (tok == "|") {
            if (current.argv.empty()) {
                throw std::runtime_error("syntax error near unexpected token '|'");
            }
            pipeline.stages.push_back(std::move(current));
            current = Stage{};
        } else if (tok == "<" || tok == ">" || tok == ">>") {
            if (i + 1 >= tokens.size() || isOperatorToken(tokens[i + 1])) {
                throw std::runtime_error("syntax error: expected filename after '" + tok + "'");
            }
            Redirection::Type type = tok == "<"    ? Redirection::Type::Input
                                      : tok == ">"  ? Redirection::Type::Output
                                                    : Redirection::Type::Append;
            current.redirs.push_back(Redirection{type, tokens[i + 1]});
            i++;  // consume target
        } else {
            current.argv.push_back(tok);
        }
    }

    if (current.argv.empty()) {
        throw std::runtime_error("syntax error: empty command");
    }
    pipeline.stages.push_back(std::move(current));

    return pipeline;
}
