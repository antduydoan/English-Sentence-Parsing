#pragma once

#include "AVLTree.h"
#include <memory>
#include <string>
#include <vector>

struct GrammarRule {
    std::string parent;
    std::string left;
    std::string right;
};

struct ParseNode {
    std::string symbol;
    std::string word; // non-empty for lexical leaves
    int start = 0;    // inclusive token index
    int end = 0;      // exclusive token index
    std::shared_ptr<ParseNode> left;
    std::shared_ptr<ParseNode> right;
};

struct ParseResult {
    bool accepted = false;
    std::vector<std::shared_ptr<ParseNode>> parseTrees;
    std::size_t chartEntryCount = 0;
};

class CYKParser {
private:
    std::vector<GrammarRule> rules;
    std::string startSymbol;

    static std::string trim(const std::string& value);
    static std::vector<std::string> tokenize(const std::string& sentence);
    static void printTree(const std::shared_ptr<ParseNode>& node,
                          std::ostream& output, int depth);

public:
    explicit CYKParser(const std::string& start = "S");

    // Grammar file format: Parent -> Left Right (binary CNF rules only).
    // Lexical preterminals are supplied by AVLTree entries.
    bool loadGrammar(const std::string& filePath);
    ParseResult parse(const std::string& sentence, const AVLTree& lexicon) const;
    void writeParseTrees(const ParseResult& result,
                         const std::string& outputPath) const;
    const std::vector<GrammarRule>& getRules() const;
};
