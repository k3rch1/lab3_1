#pragma once
#include <initializer_list>
#include "array_sequence.hpp"

template <class T>
class binary_search_tree {
public:
    enum class traversal_order {
        KLP,
        KPL,
        LPK,
        LKP,
        PKL,
        PLK
    };

private:
    struct node {
        T value_;
        std::shared_ptr<node> left;
        std::shared_ptr<node> right;

        explicit node(const T& value) : value_(value) {};

        bool operator==(const node& other) const {
            if (value_ != other.value_) return false;
            if ((left == nullptr) != (other.left == nullptr) || (right == nullptr) != (other.right == nullptr)) return false;

            return (!left || *left == *other.left) && (!right || *right == *other.right);
        }
    };

    std::shared_ptr<node> root_;

    void traverse_impl(const std::shared_ptr<node>& cur, const std::function<void(const T&)>& func, const traversal_order& order) const;

    std::shared_ptr<node> copy_impl(const std::shared_ptr<const node>& cur) const;

    std::shared_ptr<const node> find_node(const T& value) const;

    std::shared_ptr<node> balance_rec(const array_sequence<T>& values, size_t left, size_t right);

    void insert_impl(std::shared_ptr<node>& cur, const T& value);
    bool remove_impl(std::shared_ptr<node>& cur, const T& value);

public:
    binary_search_tree() = default;
    explicit binary_search_tree(const T& value) : root_(std::make_shared<node>(value)) {};
    binary_search_tree(std::initializer_list<T> values);

    binary_search_tree(const binary_search_tree& other) : root_(copy_impl(other.root_)) {};
    binary_search_tree(binary_search_tree&& other) noexcept : root_(std::move(other.root_)) {};

    binary_search_tree& operator=(const binary_search_tree& other);
    binary_search_tree& operator=(binary_search_tree&& other) noexcept;

    bool operator==(const binary_search_tree<T>& other) const;

    bool empty() const noexcept;
    void clear() noexcept;

    void insert(const T& value);
    bool contains(const T& value) const;
    bool remove(const T& value);

    size_t size() const;

    void traverse(const std::function<void(const T&)>& func, traversal_order order) const;

    template <class U>
    auto map(const std::function<U(const T&)>& func) const;

    binary_search_tree<T> filter(const std::function<bool(const T&)>& predicate) const;

    template <class U>
    U reduce(const std::function<U(const U&, const T&)>& func, U init, traversal_order order) const;

    binary_search_tree<T> extract_subtree(const T& value) const;
    bool contains_subtree(const binary_search_tree<T>& other) const;

    void balance();
};

template <class T>
binary_search_tree<T>::binary_search_tree(std::initializer_list<T> init) {
    for (const T& value : init) insert(value);
}

template <class T>
bool binary_search_tree<T>::empty() const noexcept {
    return root_ == nullptr;
}

template <class T>
void binary_search_tree<T>::clear() noexcept {
    root_.reset();
}

template <class T>
void binary_search_tree<T>::insert(const T& value) {
    insert_impl(root_, value);
}

template <class T>
void binary_search_tree<T>::insert_impl(std::shared_ptr<typename binary_search_tree<T>::node>& cur, const T& value) {
    if (!cur) {
        cur = std::make_shared<node>(value);
        return;
    }

    if (value < cur->value_) insert_impl(cur->left, value);
    else if (cur->value_ < value) insert_impl(cur->right, value);
}

template <class T>
bool binary_search_tree<T>::contains(const T& value) const {
    return find_node(value) != nullptr;
}

template <class T>
bool binary_search_tree<T>::remove(const T& value) {
    return remove_impl(root_, value);
}

template <class T>
bool binary_search_tree<T>::remove_impl(std::shared_ptr<typename binary_search_tree<T>::node>& cur, const T& value) {
    if (!cur) return false;

    if (value < cur->value_) return remove_impl(cur->left, value);
    if (cur->value_ < value) return remove_impl(cur->right, value);
    if (!cur->left) {
        auto replacement = cur->right;
        cur = std::move(replacement);
    } else if (!cur->right) {
        auto replacement = cur->left;
        cur = std::move(replacement);
    } else {
        auto min_node = cur->right;
        while (min_node->left) min_node = min_node->left;

        T successor_value = min_node->value_;
        cur->value_ = successor_value;

        remove_impl(cur->right, successor_value);
    }

    return true;
}

template <class T>
void binary_search_tree<T>::traverse_impl(const std::shared_ptr<node>& cur, const std::function<void(const T&)>& func, const traversal_order& order) const {
    if (!cur) return;

    switch (order) {
        case traversal_order::KLP:
            func(cur->value_);
            traverse_impl(cur->left, func, order);
            traverse_impl(cur->right, func, order);
            break;

        case traversal_order::KPL:
            func(cur->value_);
            traverse_impl(cur->right, func, order);
            traverse_impl(cur->left, func, order);
            break;

        case traversal_order::LPK:
            traverse_impl(cur->left, func, order);
            traverse_impl(cur->right, func, order);
            func(cur->value_);
            break;

        case traversal_order::LKP:
            traverse_impl(cur->left, func, order);
            func(cur->value_);
            traverse_impl(cur->right, func, order);
            break;

        case traversal_order::PKL:
            traverse_impl(cur->right, func, order);
            func(cur->value_);
            traverse_impl(cur->left, func, order);
            break;

        case traversal_order::PLK:
            traverse_impl(cur->right, func, order);
            traverse_impl(cur->left, func, order);
            func(cur->value_);
            break;
    }
}

template <class T>
void binary_search_tree<T>::traverse(const std::function<void(const T&)>& func, traversal_order order) const {
    traverse_impl(root_, func, order);
}

template <class T>
size_t binary_search_tree<T>::size() const {
    size_t count = 0;

    traverse([&count](const T&) {++count;}, traversal_order::KLP);

    return count;
}

template <class T>
std::shared_ptr<typename binary_search_tree<T>::node> binary_search_tree<T>::copy_impl(const std::shared_ptr<const node>& cur) const {
    if (!cur) return nullptr;

    auto copy = std::make_shared<node>(cur->value_);

    copy->left = copy_impl(cur->left);
    copy->right = copy_impl(cur->right);

    return copy;
}

template <class T>
binary_search_tree<T>& binary_search_tree<T>::operator=(const binary_search_tree<T>& other) {
    if (this != &other) root_ = copy_impl(other.root_);

    return *this;
}

template <class T>
binary_search_tree<T>& binary_search_tree<T>::operator=(binary_search_tree<T>&& other) noexcept {
    if (this != &other) root_ = std::move(other.root_);

    return *this;
}

template <class T>
template <class U>
auto binary_search_tree<T>::map(const std::function<U(const T&)>& func) const {
    binary_search_tree<decltype(func(std::declval<T>()))> result;

    traverse([&](const T& value) {
        result.insert(func(value));
    }, traversal_order::KLP);

    return result;
}

template <class T>
binary_search_tree<T> binary_search_tree<T>::filter(const std::function<bool(const T&)>& predicate) const {
    binary_search_tree<T> result;

    traverse([&](const T& value) {
        if (predicate(value)) result.insert(value);
    }, traversal_order::KLP);

    return result;
}

template <class T>
template <class U>
U binary_search_tree<T>::reduce(const std::function<U(const U&, const T&)>& func, U init, traversal_order order) const {
    U result = init;

    traverse([&](const T& value) {
        result = func(result, value);
    }, order);

    return result;
}

template <class T>
std::shared_ptr<const typename binary_search_tree<T>::node> binary_search_tree<T>::find_node(const T& value) const {
    std::shared_ptr<const node> cur = root_;

    while (cur) {
        if (cur->value_ < value)cur = cur->right;
        else if (value < cur->value_) cur = cur->left;
        else return cur;
    }

    return nullptr;
}

template<class T>
binary_search_tree<T> binary_search_tree<T>::extract_subtree(const T& value) const {
    auto found = find_node(value);
    binary_search_tree<T> res;
    res.root_ = copy_impl(found);

    return res;
}

template <class T>
bool binary_search_tree<T>::contains_subtree(const binary_search_tree<T>& other) const {
    if (other.empty()) return true;

    auto cur = find_node(other.root_->value_);

    return cur && *cur == *other.root_;
}

template <class T>
bool binary_search_tree<T>::operator==(const binary_search_tree<T>& other) const {
    if (this == &other) return true;
    if (!root_ || !other.root_) return !root_ && !other.root_;

    return *root_ == *other.root_;
}

template <class T>
std::shared_ptr<typename binary_search_tree<T>::node> binary_search_tree<T>::balance_rec(const array_sequence<T>& values, size_t left, size_t right) {
    if (left >= right) return nullptr;

    size_t mid = left + (right - left) / 2;

    auto cur = std::make_shared<node>(values[mid]);

    cur->left = balance_rec(values, left, mid);
    cur->right = balance_rec(values, mid + 1, right);

    return cur;
}

template <class T>
void binary_search_tree<T>::balance() {
    array_sequence<T> values(size());
    size_t index = 0;

    traverse([&](const T& value) {
        values[index++] = value;
    }, traversal_order::LKP);

    root_ = balance_rec(values, 0, values.size());
}