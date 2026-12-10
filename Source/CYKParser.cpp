#include "CYKParser.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

CYKParser::CYKParser(const std::string& start) : startSymbol(start) {}

std::string CYKParser::trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::vector<std::string> CYKParser::tokenize(const std::string& sentence) {
    std::istringstream stream(sentence);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token) {
        while (!token.empty() && std::string(".,!?;:\"()[]{}").find(token.front()) != std::string::npos)
            token.erase(token.begin());
        while (!token.empty() && std::string(".,!?;:\"()[]{}").find(token.back()) != std::string::npos)
            token.pop_back();
        if (token.empty()) continue;
        std::transform(token.begin(), token.end(), token.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        tokens.push_back(token);
    }
    return tokens;
}

bool CYKParser::loadGrammar(const std::string& filePath) {
    std::ifstream input(filePath);
    if (!input.is_open()) return false;

    rules.clear();
    std::string line;
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        const auto arrow = line.find("->");
        if (arrow == std::string::npos) continue;

        const std::string parent = trim(line.substr(0, arrow));
        std::istringstream rhs(line.substr(arrow + 2));
        std::string left, right, extra;
        if (!(rhs >> left >> right) || (rhs >> extra)) {
            // This implementation deliberately accepts binary CNF rules only.
            continue;
        }
        rules.push_back({parent, left, right});
    }
    return true;
}

ParseResult CYKParser::parse(const std::string& sentence, const AVLTree& lexicon) const {
    const std::vector<std::string> words = tokenize(sentence);
    ParseResult result;
    const int n = static_cast<int>(words.size());
    if (n == 0) return result;

    using Cell = std::vector<std::shared_ptr<ParseNode>>;
    std::vector<std::vector<Cell>> chart(n + 1, std::vector<Cell>(n + 1));

    // Base case: lexical lookup supplies preterminal categories for each token.
    for (int i = 0; i < n; ++i) {
        const auto entries = lexicon.search(words[i]);
        for (const auto& entry : entries) {
            auto leaf = std::make_shared<ParseNode>();
            leaf->symbol = entry.partOfSpeech;
            leaf->word = words[i];
            leaf->start = i;
            leaf->end = i + 1;
            chart[i][i + 1].push_back(leaf);
        }
    }

    // Dynamic programming: process spans in increasing length.
    for (int spanLength = 2; spanLength <= n; ++spanLength) {
        for (int i = 0; i <= n - spanLength; ++i) {
            const int j = i + spanLength;
            for (int k = i + 1; k < j; ++k) {
                const Cell& leftCell = chart[i][k];
                const Cell& rightCell = chart[k][j];

                for (const auto& rule : rules) {
                    for (const auto& leftNode : leftCell) {
                        if (leftNode->symbol != rule.left) continue;
                        for (const auto& rightNode : rightCell) {
                            if (rightNode->symbol != rule.right) continue;

                            auto parent = std::make_shared<ParseNode>();
                            parent->symbol = rule.parent;
                            parent->start = i;
                            parent->end = j;
                            parent->left = leftNode;
                            parent->right = rightNode;
                            chart[i][j].push_back(parent);
                        }
                    }
                }
            }
        }
    }

    for (const auto& node : chart[0][n]) {
        if (node->symbol == startSymbol) result.parseTrees.push_back(node);
    }
    result.accepted = !result.parseTrees.empty();

    for (int i = 0; i <= n; ++i)
        for (int j = i + 1; j <= n; ++j)
            result.chartEntryCount += chart[i][j].size();

    return result;
}

void CYKParser::printTree(const std::shared_ptr<ParseNode>& node,
                          std::ostream& output, int depth) {
    if (!node) return;
    output << std::string(depth * 2, ' ') << node->symbol;
    if (!node->word.empty()) output << " : " << node->word;
    output << '\n';
    printTree(node->left, output, depth + 1);
    printTree(node->right, output, depth + 1);
}

void CYKParser::writeParseTrees(const ParseResult& result,
                                const std::string& outputPath) const {
    std::ofstream output(outputPath);
    if (!output.is_open()) return;

    if (!result.accepted) {
        output << "No parse was found under the configured lexicon and grammar.\n";
        return;
    }
    output << "Accepted. Number of parse trees: " << result.parseTrees.size() << "\n\n";
    for (std::size_t i = 0; i < result.parseTrees.size(); ++i) {
        output << "Parse tree " << (i + 1) << ":\n";
        printTree(result.parseTrees[i], output, 0);
        output << '\n';
    }
}

const std::vector<GrammarRule>& CYKParser::getRules() const {
    return rules;
}
