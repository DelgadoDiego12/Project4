//
// Created by Diego Delgado on 11/4/25.
//
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include <cctype>
#include <filesystem>

using HeaderPairs = std::vector<std::pair<std::string, std::string>>;

struct Node {
    Node* left = nullptr;
    Node* right = nullptr;
    bool is_leaf = false;
    std::string word;
};

class HuffmanTree {
public:
    //Constructor
    //Pre: None
    //Post: root != nullptr; root->is_leaf = false; root has no children
    HuffmanTree() { root = new Node(); }

    //Destructor
    //Pre: none
    //Post: all nodes previously owned by the tree are freed; root deleted.
    ~HuffmanTree() { deleteTree(root); }

    //buildFromHeader
    //Pre: pairs contain valid (word,code) entries; codes made of 0's and 1's only
    //Post: builds Huffman tree from header; returns false if invalid
    bool buildFromHeader(const std::vector<std::pair<std::string, std::string>>& pairs, std::string& err) {
        deleteTree(root);
        root = new Node();

        for (const auto& [word,code] : pairs) {
            if (word.empty() || code.empty()) {
                err = "Invalid header entry.";
                return false;
            }
            Node* cur = root;
            for (char c: code) {
                if (c == '0') {
                    if (!cur->left) cur->left = new Node();
                    cur = cur->left;
                } else if (c == '1') {
                    if (!cur->right) cur->right = new Node();
                    cur = cur->right;
                } else if (std::isspace(static_cast<unsigned char>(c))) {
                    continue;
                } else {
                    err = "Invalid code character (must be 0 or 1).";
                    return false;
                }
            }
            if (cur->is_leaf) {
                err = "Duplicate code path in header.";
                return false;
            }
            cur->is_leaf = true;
            cur->word = word;
        }
        return true;
    }

    //decode
    //Pre: tree already build; input contains only 0/1 and whitespace
    //Post: decoded words written to output; returns false if decode fails
    bool decode(std::istream& code_stream, std::ostream& out, std::string& err) const {
        if (!root) {
            err = "Decoder tree is empty";
            return false;
        }
        Node* cur = root;
        char ch;
        bool saw_bit = false;

        while (code_stream.get(ch)) {
            if (ch == '0' || ch == '1') {
                saw_bit = true;
                cur = (ch == '0') ? cur->left : cur->right;
                if (!cur) {
                    err = "Invalid bit path in code file.";
                    return false;
                }
                if (cur->is_leaf) {
                    out << cur->word << '\n';
                    cur = root;
                }
            } else if (ch == '\n' || ch == '\r' || std::isspace(static_cast<unsigned char>(ch))) {
                continue;
            } else {
                err = "Invalid character in code file (not 0/1/whitespace).";
                return false;
            }
        }
        if (saw_bit && cur != root && !cur->is_leaf) {
            err = "Code file ended in the middle of a codeword";
            return false;
        }
        return true;
    }
private:
    Node* root = nullptr;

    //deleteTree
    //Pre: None
    //Post: frees all nodes in the subtree
    void deleteTree(Node* n) {
        if (!n) return;
        deleteTree(n->left);
        deleteTree(n->right);
        delete n;
    }
};

//readHeader
//Pre: hdr_path refers to readable file with <word> <code> pairs
//Post: fills pairs; returns false if malformed
bool readHeader(const std::string& hdr_path, std::vector<std::pair<std::string, std::string>>& pairs, std::string& err) {
    std::ifstream in(hdr_path);
    if (!in) {
        err = "Cannot open header file: " + hdr_path;
        return false;
    }
    std::string line;
    size_t line_no = 0;
    while (std::getline(in, line)) {
        ++line_no;
        if (line.empty()) continue;

        if (line[0] == '0' || line[0] == '1') {
            err = "Header line " + std::to_string(line_no) + " starts with a bit (0/1).";
            return false;
        }
        std::istringstream iss(line);
        std::string word, code;
        if (!(iss >> word >> code)) {
            err = "Malformed header line " + std::to_string(line_no) + ".";
            return false;
        }
        pairs.emplace_back(word, code);
    }
    return true;
}

//outputPathFromHeader
//Pre: hdr_path is valid string
//Post: returns path with .tokens_decoded extension
std::string outputPathFromHeader(const std::string& hdr_path) {
    size_t slash = hdr_path.find_last_of("/\\");
    std::string dir = (slash == std::string::npos) ? "" : hdr_path.substr(0, slash + 1);

    std::string base = (slash == std::string::npos) ? hdr_path : hdr_path.substr(slash + 1);
    size_t dot = base.find_last_of(".");
    if (dot != std::string::npos) base =  base.substr(0, dot);
    return dir + base + ".tokens_decoded";
}

//firstNonWsChar
//Pre: path points to readable file
//Post: sets out to first non-space char or '\0' if none
bool firstNonWsChar(const std::string& path, char& out, std::string& err) {
    std::ifstream in(path);
    if (!in) {
        err = "Cannot open file: " + path;
        return false;
    }
    char c;
    while (in.get(c)) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            out = c;
            return true;
        }
    }
    out = '\0';
    return true;
}

//resolvePath
//Pre: none
//Post: returns path if exists, else tries input_output/path
static std::string resolvePath(const std::string& path) {
    using std::filesystem::exists;
    if (exists(path)) return path;
    std::string alt = "input_output/" + path;
    if (exists(alt)) return alt;
    return path;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <header.hdr> <codes.code>\n";
        return 1;
    }

    const std::string hdr_path = resolvePath(argv[1]);
    const std::string code_path = resolvePath(argv[2]);

    {
        std::ifstream h(hdr_path);
        if (!h) {std::cerr << "Error opening file " << hdr_path << "\n"; return 1;}

    }
    {
        std::ifstream c(code_path);
        if (!c) {std::cerr << "Error opening file " << code_path << "\n"; return 1;}
    }
    char ch;
    std::string err;
    if (!firstNonWsChar(hdr_path, ch, err)) {
        std::cerr << "Error: " << err << "\n"; return 1;
    }
    if (ch == '0' || ch == '1') { std::cerr << "Error: header starts with a bit.\n"; return 1;}
    if (!firstNonWsChar(code_path, ch, err)) { std::cerr << "Error: " << err << "\n"; return 1;}
    if (!(ch == '0' || ch == '1')) { std::cerr << "Error: code file must start with a 0 or 1.\n"; return 1;}

    std::vector<std::pair<std::string, std::string>> pairs;
    if (!readHeader(hdr_path, pairs, err)) {
        std::cerr << "Error reading header: " << err << "\n"; return 1;
    }

    HuffmanTree decoder;
    if (!decoder.buildFromHeader(pairs, err)) {
        std::cerr << "Error building tree: " << err << "\n"; return 1;
    }

    std::ifstream code_stream(code_path);
    const std::string out_path = outputPathFromHeader(hdr_path);
    std::ofstream out(out_path);
    if (!out) {std::cerr << "Error cannot create output file: " << out_path << "\n"; return 1;}

    if (!decoder.decode(code_stream, out, err)) {
        std::cerr << "Error decoding: " << err << "\n"; return 1;
    }
    std::cout << "Decoded output written to " << out_path << "\n";
    return 0;
};
