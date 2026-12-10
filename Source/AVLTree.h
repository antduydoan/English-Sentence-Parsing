#pragma once

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

struct LexicalEntry {
    std::string lemma;
    std::string partOfSpeech;
    std::string features;
};

class AVLTree {
private:
    struct Node {
        std::string key;                 // normalized lemma
        std::vector<LexicalEntry> entries; // one lemma may have multiple POS entries
        int height;
        Node* left;
        Node* right;

        explicit Node(const std::string& k);
    };

    Node* root = nullptr;

    static int height(const Node* node);
    static int balanceFactor(const Node* node);
    static void updateHeight(Node* node);
    static Node* rotateLeft(Node* x);
    static Node* rotateRight(Node* y);
    static Node* rebalance(Node* node);
    static Node* insertNode(Node* node, const LexicalEntry& entry);
    static const Node* findNode(const Node* node, const std::string& key);
    static void collectInOrder(const Node* node, std::vector<LexicalEntry>& out);
    static void destroy(Node* node);
    static std::string normalize(const std::string& text);

public:
    AVLTree() = default;
    ~AVLTree();

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    // Inserts a lexical entry. Duplicate lemma/POS pairs are ignored.
    void insert(const LexicalEntry& entry);

    // Returns every lexical entry associated with the lemma; empty if absent.
    std::vector<LexicalEntry> search(const std::string& lemma) const;

    // Loads rows in the format: lemma|POS|features
    // Blank lines and lines beginning with # are ignored.
    bool loadFromFile(const std::string& filePath);

    std::vector<LexicalEntry> getAllEntries() const;
    std::size_t distinctLemmaCount() const;
    bool empty() const;
};
