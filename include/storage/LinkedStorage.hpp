#ifndef LinkedStorage_hpp
#define LinkedStorage_hpp

#include <stdio.h>
#include <unordered_map>
#include <optional>

namespace ECE141 {

	template<typename KeyType, typename ValueType>
	class LinkedMap {
	private:
		struct Node {
			Node(KeyType aKey, ValueType aValue) : key(aKey), value(aValue), prev(nullptr), next(nullptr) {}

			KeyType key;
			ValueType value;
			Node* prev;
			Node* next;
		};

		std::unordered_map<KeyType, Node*> map;
		Node* head;
		Node* tail;

		void addNodeToHead(Node* aNode) {
			aNode->next = head;
			aNode->prev = nullptr;
			if (head) {
				head->prev = aNode;
			}
			head = aNode;
			if (!tail) {
				tail = head;
			}
		}

		void removeNode(Node* aNode) {
			if (aNode->prev) {
				aNode->prev->next = aNode->next;
			} else {
				head = aNode->next;
			}
			if (aNode->next) {
				aNode->next->prev = aNode->prev;
			} else {
				tail = aNode->prev;
			}
		}

		void moveToHead(Node* aNode) {
			removeNode(aNode);
			addNodeToHead(aNode);
		}

		void remove(Node* aNode) {
			removeNode(aNode);
			map.erase(aNode->key);
			delete aNode;
		}
	public:
		LinkedMap(size_t aCapacity = 0) : head(nullptr), tail(nullptr), capacity(aCapacity) {};

		std::optional<ValueType> get(KeyType aKey) {
			if (map.find(aKey) == map.end()) {
				return std::nullopt;
			}
			Node* node = map[aKey];
			moveToHead(node);
			return node->value;
		}

		void put(KeyType aKey, ValueType aValue) {
			if (map.find(aKey) != map.end()) {
				Node* node = map[aKey];
				node->value = aValue; // Update the aValue
				moveToHead(node); // Move the node to the head
			} else {
				if (map.size() + 1 > capacity) {
					remove(tail);
				}
				Node* newNode = new Node(aKey, aValue);
				map[aKey] = newNode;
				addNodeToHead(newNode);
			}
		}

		~LinkedMap() {
			Node* current = head;
			while (current) {
				Node* next = current->next;
				delete current;
				current = next;
			}
		}

		size_t capacity;
	};

}
#endif /* LinkedStorage_hpp */