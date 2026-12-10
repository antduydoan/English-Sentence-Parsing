#include "AVLTree.h"

AVLTree::Node::Node(const std::string& k)
    : key(k), height(0), left(nullptr), right(nullptr) {}

int AVLTree::height(const Node* node) {
    return node ? node->height : -1;
}

int AVLTree::balanceFactor(const Node* node) {
    return node ? height(node->left) - height(node->right) : 0;
}

void AVLTree::updateHeight(Node* node) {
    if (node) node->height = 1 + std::max(height(node->left), height(node->right));
}

AVLTree::Node* AVLTree::rotateRight(Node* y) {
    Node* x = y->left;
    Node* middle = x->right;
    x->right = y;
    y->left = middle;
    updateHeight(y);
    updateHeight(x);
    return x;
}

AVLTree::Node* AVLTree::rotateLeft(Node* x) {
    Node* y = x->right;
    Node* middle = y->left;
    y->left = x;
    x->right = middle;
    updateHeight(x);
    updateHeight(y);
    return y;
}

AVLTree::Node* AVLTree::rebalance(Node* node) {
    if (!node) return nullptr;
    updateHeight(node);
    const int bf = balanceFactor(node);

    if (bf > 1) {
        if (balanceFactor(node->left) < 0)
            node->left = rotateLeft(node->left);  // LR: first rotate child
        return rotateRight(node);                 // LL or completed LR
    }
    if (bf < -1) {
        if (balanceFactor(node->right) > 0)
            node->right = rotateRight(node->right); // RL: first rotate child
        return rotateLeft(node);                    // RR or completed RL
    }
    return node;
}

std::string AVLTree::normalize(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

AVLTree::Node* AVLTree::insertNode(Node* node, const LexicalEntry& entry) {
    const std::string key = normalize(entry.lemma);
    if (!node) {
        Node* created = new Node(key);
        created->entries.push_back(entry);
        return created;
    }

    if (key < node->key) {
        node->left = insertNode(node->left, entry);
    } else if (key > node->key) {
        node->right = insertNode(node->right, entry);
    } else {
        const bool duplicate = std::any_of(
            node->entries.begin(), node->entries.end(),
            [&](const LexicalEntry& current) {
                return normalize(current.partOfSpeech) == normalize(entry.partOfSpeech);
            });
        if (!duplicate) node->entries.push_back(entry);
        return node;
    }
    return rebalance(node);
}

const AVLTree::Node* AVLTree::findNode(const Node* node, const std::string& key) {
    if (!node || node->key == key) return node;
    return key < node->key ? findNode(node->left, key) : findNode(node->right, key);
}

void AVLTree::collectInOrder(const Node* node, std::vector<LexicalEntry>& out) {
    if (!node) return;
    collectInOrder(node->left, out);
    out.insert(out.end(), node->entries.begin(), node->entries.end());
    collectInOrder(node->right, out);
}

void AVLTree::destroy(Node* node) {
    if (!node) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

AVLTree::~AVLTree() {
    destroy(root);
}

void AVLTree::insert(const LexicalEntry& entry) {
    if (entry.lemma.empty() || entry.partOfSpeech.empty()) return;
    root = insertNode(root, entry);
}

std::vector<LexicalEntry> AVLTree::search(const std::string& lemma) const {
    const Node* found = findNode(root, normalize(lemma));
    return found ? found->entries : std::vector<LexicalEntry>{};
}

bool AVLTree::loadFromFile(const std::string& filePath) {
    std::ifstream input(filePath);
    if (!input.is_open()) return false;

    std::string line;
    while (std::getline(input, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::stringstream ss(line);
        std::string lemma, pos, features;
        if (std::getline(ss, lemma, '|') && std::getline(ss, pos, '|')) {
            std::getline(ss, features);
            insert({lemma, pos, features});
        }
    }
    return true;
}

std::vector<LexicalEntry> AVLTree::getAllEntries() const {
    std::vector<LexicalEntry> result;
    collectInOrder(root, result);
    return result;
}

std::size_t AVLTree::distinctLemmaCount() const {
    const auto entries = getAllEntries();
    std::size_t count = 0;
    std::string previous;
    for (const auto& entry : entries) {
        const std::string current = normalize(entry.lemma);
        if (current != previous) {
            ++count;
            previous = current;
        }
    }
    return count;
}

bool AVLTree::empty() const {
    return root == nullptr;
}
