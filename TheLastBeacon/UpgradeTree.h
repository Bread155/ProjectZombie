#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct GameState;

// UpgradeTree demonstrates the tree ADT and a custom depth-first iterator.
class UpgradeTree {
public:
    struct Node {
        std::string name;
        std::unordered_map<std::string, int> cost;
        std::function<void(GameState &)> apply;
        bool completed = false;
        std::vector<Node *> prerequisites;
        std::vector<std::unique_ptr<Node>> children;
    };

    class iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = Node;
        using difference_type = std::ptrdiff_t;
        using pointer = Node *;
        using reference = Node &;

        iterator() = default;
        explicit iterator(Node *root) {
            if (root) stack.push_back(root);
        }

        reference operator*() const { return *stack.back(); }
        pointer operator->() const { return stack.back(); }

        iterator &operator++() {
            Node *node = stack.back();
            stack.pop_back();
            for (auto it = node->children.rbegin(); it != node->children.rend(); ++it) {
                stack.push_back(it->get());
            }
            return *this;
        }

        iterator operator++(int) {
            iterator tmp(*this);
            ++(*this);
            return tmp;
        }

        bool operator==(const iterator &rhs) const { return stack == rhs.stack; }
        bool operator!=(const iterator &rhs) const { return !(*this == rhs); }

    private:
        std::vector<Node *> stack;
    };

    UpgradeTree() = default;

    Node *setRoot(std::unique_ptr<Node> r) {
        root = std::move(r);
        return root.get();
    }

    Node *getRoot() const { return root.get(); }

    iterator begin() { return iterator(root.get()); }
    iterator end() { return iterator(); }
    iterator begin() const { return iterator(root.get()); }
    iterator end() const { return iterator(); }

private:
    std::unique_ptr<Node> root;
};
