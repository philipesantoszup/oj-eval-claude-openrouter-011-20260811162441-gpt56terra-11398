#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct node {
		T value;
		node *left;
		node *right;
		size_t dist;

		node(const T &value) : value(value), left(nullptr), right(nullptr), dist(1) {}
	};

	/* A meld plan records every comparison before changing a pointer. */
	struct decision {
		bool take_second;
		decision *next;
		decision(bool take_second) : take_second(take_second), next(nullptr) {}
	};

	node *root;
	size_t count;
	Compare compare;

	static size_t distance(const node *current) {
		return current == nullptr ? 0 : current->dist;
	}

	static void destroy(node *current) {
		if (current == nullptr) return;
		destroy(current->left);
		destroy(current->right);
		delete current;
	}

	static void destroy_decisions(decision *current) {
		while (current != nullptr) {
			decision *next = current->next;
			delete current;
			current = next;
		}
	}

	/* This phase can throw only before an operation changes either heap. */
	decision *make_plan(const node *first, const node *second) const {
		if (first == nullptr || second == nullptr) return nullptr;
		bool take_second = compare(first->value, second->value);
		decision *current = new decision(take_second);
		try {
			if (take_second)
				current->next = make_plan(second->right, first);
			else
				current->next = make_plan(first->right, second);
			return current;
		} catch (...) {
			destroy_decisions(current);
			throw;
		}
	}

	/* All comparator calls occurred in make_plan, so this cannot throw. */
	static node *meld(node *first, node *second, decision *plan) {
		if (first == nullptr) return second;
		if (second == nullptr) return first;

		node *larger = first;
		node *smaller = second;
		if (plan->take_second) {
			larger = second;
			smaller = first;
		}
		decision *next = plan->next;
		delete plan;
		larger->right = meld(larger->right, smaller, next);
		if (distance(larger->left) < distance(larger->right)) {
			node *temporary = larger->left;
			larger->left = larger->right;
			larger->right = temporary;
		}
		larger->dist = distance(larger->right) + 1;
		return larger;
	}

	static node *clone(const node *current) {
		if (current == nullptr) return nullptr;
		node *result = new node(current->value);
		try {
			result->left = clone(current->left);
			result->right = clone(current->right);
			result->dist = current->dist;
			return result;
		} catch (...) {
			destroy(result);
			throw;
		}
	}

public:
	/**
	 * @brief default constructor
	 */
	priority_queue() : root(nullptr), count(0), compare() {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(nullptr), count(other.count), compare(other.compare) {
		root = clone(other.root);
	}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() {
		destroy(root);
	}

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		priority_queue copy(other);
		compare = copy.compare;
		node *old_root = root;
		root = copy.root;
		count = copy.count;
		copy.root = old_root;
		return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
		if (root == nullptr) throw container_is_empty();
		return root->value;
	}

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
		node *added = new node(e);
		decision *plan = nullptr;
		try {
			plan = make_plan(root, added);
		} catch (...) {
			delete added;
			throw runtime_error();
		}
		root = meld(root, added, plan);
		++count;
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
		if (root == nullptr) throw container_is_empty();
		decision *plan = nullptr;
		try {
			plan = make_plan(root->left, root->right);
		} catch (...) {
			throw runtime_error();
		}
		node *old_root = root;
		root = meld(root->left, root->right, plan);
		delete old_root;
		--count;
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const {
		return count;
	}

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const {
		return root == nullptr;
	}

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
		if (this == &other || other.root == nullptr) return;
		decision *plan = nullptr;
		try {
			plan = make_plan(root, other.root);
		} catch (...) {
			throw runtime_error();
		}
		root = meld(root, other.root, plan);
		count += other.count;
		other.root = nullptr;
		other.count = 0;
	}
};

}

#endif
