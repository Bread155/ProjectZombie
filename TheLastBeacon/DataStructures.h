#pragma once

#include <forward_list>
#include <functional>
#include <iostream>
#include <memory>
#include <queue>
#include <stack>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct GameState; // Forward declaration for functors storing callbacks.

// The EventLog uses a forward_list to efficiently insert new events at the front.
class EventLog {
public:
    void push(const std::string &msg) {
        entries.push_front(msg);
        trim();
    }

    void print() const {
        std::cout << "================ LOG ================\n";
        for (const auto &entry : entries) {
            std::cout << " - " << entry << '\n';
        }
    }

private:
    void trim() {
        const int maxEntries = 20;
        int count = 0;
        auto prev = entries.before_begin();
        for (auto it = entries.begin(); it != entries.end(); ++it) {
            ++count;
            if (count > maxEntries) {
                entries.erase_after(prev);
                break;
            }
            ++prev;
        }
    }

    std::forward_list<std::string> entries;
};

// Custom doubly linked list node representing a scavenging location.
struct LocationNode {
    std::string name;
    std::unordered_map<std::string, int> yield;
    LocationNode *prev = nullptr;
    LocationNode *next = nullptr;
};

// LocationMap demonstrates a doubly linked list with a bidirectional iterator.
class LocationMap {
public:
    class iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = LocationNode;
        using difference_type = std::ptrdiff_t;
        using pointer = LocationNode *;
        using reference = LocationNode &;

        explicit iterator(LocationNode *node = nullptr) : node(node) {}

        reference operator*() const { return *node; }
        pointer operator->() const { return node; }

        iterator &operator++() {
            if (node) node = node->next;
            return *this;
        }

        iterator operator++(int) {
            iterator tmp(*this);
            ++(*this);
            return tmp;
        }

        iterator &operator--() {
            if (node) node = node->prev;
            return *this;
        }

        iterator operator--(int) {
            iterator tmp(*this);
            --(*this);
            return tmp;
        }

        bool operator==(const iterator &rhs) const { return node == rhs.node; }
        bool operator!=(const iterator &rhs) const { return node != rhs.node; }

    private:
        LocationNode *node;
    };

    LocationMap() = default;

    LocationNode *addLocation(const std::string &name, std::unordered_map<std::string, int> yield) {
        nodes.push_back(std::make_unique<LocationNode>());
        auto *node = nodes.back().get();
        node->name = name;
        node->yield = std::move(yield);
        if (!head) {
            head = node;
        } else {
            LocationNode *tail = head;
            while (tail->next) tail = tail->next;
            tail->next = node;
            node->prev = tail;
        }
        return node;
    }

    iterator begin() { return iterator(head); }
    iterator end() { return iterator(nullptr); }
    iterator begin() const { return iterator(head); }
    iterator end() const { return iterator(nullptr); }

    LocationNode *front() const { return head; }

private:
    std::vector<std::unique_ptr<LocationNode>> nodes;
    LocationNode *head = nullptr;
};

// The UndoStack uses the stack ADT to store resource deltas for undoable actions.
class UndoStack {
public:
    void push(const std::unordered_map<std::string, int> &delta) { changes.push(delta); }
    bool empty() const { return changes.empty(); }

    std::unordered_map<std::string, int> pop() {
        auto top = changes.top();
        changes.pop();
        return top;
    }

private:
    std::stack<std::unordered_map<std::string, int>> changes;
};

// PlannedAction bundles a label with a callback, stored in an ActionQueue.
struct PlannedAction {
    std::string name;
    std::function<void(GameState &)> execute;
};

// The ActionQueue demonstrates the queue ADT for ordered action resolution.
class ActionQueue {
public:
    void push(const PlannedAction &action) { actions.push(action); }
    bool empty() const { return actions.empty(); }

    PlannedAction pop() {
        PlannedAction action = actions.front();
        actions.pop();
        return action;
    }

    std::size_t size() const { return actions.size(); }

private:
    std::queue<PlannedAction> actions;
};
