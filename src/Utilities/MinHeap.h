#pragma once

#include <utility>
#include <vector>


/*
**	Binary min heap of pointers, replacing PriorityQueueClass.
**
**	Deliberately NOT std::priority_queue / std::push_heap: the original's tie rules decide the
**	expansion order of equal-score siblings, which decides which path comes out. Keep them:
**	  - Insert sifts up while the node is strictly less than its parent.
**	  - Sift down moves toward a child only when it is strictly less; left wins ties over right.
**	  - Replace_Root swaps in when node >= root (equal scores replace).
**
**	The heap stores pointers, so nodes must outlive their time in the queue. Slot 0 is unused.
*/
template<typename T>
class MinHeap
{
public:
	explicit MinHeap(int max_items) : MaxItems(max_items)
	{
		Heap.reserve(max_items + 1);
		Heap.push_back(nullptr);
	}

	void Clear(void) { Heap.resize(1); }
	int Count(void) const { return (int)Heap.size() - 1; }
	bool Empty(void) const { return Heap.size() == 1; }

	/// Refused (false) when full. The queue never grows.
	bool Insert(T& node)
	{
		if (Count() >= MaxItems) return false;

		Heap.push_back(&node);
		Sift_Up(Count());
		return true;
	}

	T* Extract_Min(void)
	{
		if (Empty()) return nullptr;

		T* min = Heap[1];
		Heap[1] = Heap.back();
		Heap.pop_back();
		if (!Empty()) Sift_Down(1);
		return min;
	}

	/// Returns whichever of the node and the current root is smaller, keeping the other.
	T* Replace_Root(T& node)
	{
		if (Empty()) return &node;

		T* old_root = Heap[1];
		if (node < *old_root) return &node;

		Heap[1] = &node;
		Sift_Down(1);
		return old_root;
	}

private:
	void Sift_Up(int index)
	{
		T* node = Heap[index];
		while (index > 1)
		{
			const int parent = index >> 1;
			if (!(*node < *Heap[parent])) break;

			Heap[index] = Heap[parent];
			index = parent;
		}
		Heap[index] = node;
	}

	void Sift_Down(int index)
	{
		const int count = Count();
		while (true)
		{
			const int left = index << 1;
			const int right = left + 1;

			int smallest = (left <= count && *Heap[left] < *Heap[index]) ? left : index;
			smallest = (right <= count && *Heap[right] < *Heap[smallest]) ? right : smallest;
			if (smallest == index) return;

			std::swap(Heap[index], Heap[smallest]);
			index = smallest;
		}
	}

private:
	std::vector<T*> Heap;
	int MaxItems;
};