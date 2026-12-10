#include "AVLTree.h"
#include "CYKParser.h"
#include <iostream>

int main() {
    AVLTree lexicon;
    CYKParser parser("S");

    if (!lexicon.loadFromFile("Data/UpdateLexicon.txt")) {
        std::cerr << "Could not open Data/Lexicon.txt\n";
        return 1;
    }
    if (!parser.loadGrammar("Data/UpdateGrammar.txt")) {
        std::cerr << "Could not open Data/Grammar.txt\n";
        return 1;
    }

    std::cout << "English Sentence Parser (AVL + CYK)\n";
    std::cout << "Enter a sentence (or type exit):\n";

    std::string sentence;
    while (std::getline(std::cin, sentence)) {
        if (sentence == "exit") break;
        const ParseResult result = parser.parse(sentence, lexicon);

        if (result.accepted) {
            std::cout << "Accepted by the configured grammar. "
                      << result.parseTrees.size() << " parse tree(s) found.\n";
            parser.writeParseTrees(result, "Output/ParseTree.txt");
            std::cout << "Parse trees written to Output/ParseTree.txt\n";
        } else {
            std::cout << "Not accepted by the configured grammar.\n";
        }
        std::cout << "\nEnter another sentence (or type exit):\n";
    }
    return 0;
}
