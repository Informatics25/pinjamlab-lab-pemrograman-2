#ifndef PINJAMLAB_STRUCTURES_BINARY_TREE_HPP
#define PINJAMLAB_STRUCTURES_BINARY_TREE_HPP

// From-scratch CategoryTree supporting DFS (via our Stack) and BFS (via our Queue).
// Demonstrates that swapping Stack for Queue turns depth-first traversal into
// breadth-first traversal with identical loop mechanics.

#include "pinjamlab/structures/queue.hpp"
#include "pinjamlab/structures/stack.hpp"

#include <string>
#include <utility>
#include <vector>

namespace pinjamlab::structures {

class CategoryTree {
public:
    struct Node {
        std::string name;
        std::vector<Node*> children;
        explicit Node(std::string n) : name(std::move(n)) {}
        ~Node() {
            for (Node* child : children) delete child;
        }
        Node(const Node&) = delete;
        Node& operator=(const Node&) = delete;
    };

    explicit CategoryTree(std::string rootName)
        : root_(new Node(std::move(rootName))) {}

    ~CategoryTree() { delete root_; }

    CategoryTree(const CategoryTree&) = delete;
    CategoryTree& operator=(const CategoryTree&) = delete;

    Node* root() noexcept { return root_; }
    const Node* root() const noexcept { return root_; }

    Node* addChild(Node* parent, std::string childName) {
        if (!parent) return nullptr;
        Node* child = new Node(std::move(childName));
        parent->children.push_back(child);
        return child;
    }

    // Depth-First Search using our from-scratch Stack<const Node*>
    [[nodiscard]] std::vector<std::string> dfs() const {
        std::vector<std::string> order;
        if (!root_) return order;
        Stack<const Node*> pending;
        pending.push(root_);
        while (!pending.empty()) {
            const Node* cur = pending.top();
            pending.pop();
            order.push_back(cur->name);
            // Push children in reverse so leftmost child is popped first
            for (auto it = cur->children.rbegin(); it != cur->children.rend(); ++it) {
                pending.push(*it);
            }
        }
        return order;
    }

    // Breadth-First Search using our from-scratch Queue<const Node*>
    [[nodiscard]] std::vector<std::string> bfs() const {
        std::vector<std::string> order;
        if (!root_) return order;
        Queue<const Node*> pending;
        pending.push(root_);
        while (!pending.empty()) {
            const Node* cur = pending.front();
            pending.pop();
            order.push_back(cur->name);
            for (const Node* child : cur->children) {
                pending.push(child);
            }
        }
        return order;
    }

private:
    Node* root_ = nullptr;
};

} // namespace pinjamlab::structures

#endif // PINJAMLAB_STRUCTURES_BINARY_TREE_HPP
