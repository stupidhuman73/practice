#include "node_stack.h"
#include<iostream>
using namespace std;

node_stack::node_stack() {
	top = nullptr;
	size = 0;
};
node_stack::~node_stack() {
	Node* del_node;
	for (int i = 0; i < size;i++)
	{
		del_node = top;
		top = top->next;
		delete del_node;
	}
}
bool node_stack::isEmpty() const
{
	return size == 0;
};
void node_stack::push(Item item)
{
	Node* new_node;
	new_node = new Node;
	new_node->data = item;
	new_node->next = top;
	top = new_node;
	size++;
};
Item node_stack::readTop() const
{
	return top->data;
};
Item node_stack::pop()
{
	if (!isEmpty())
	{
		Node* old_node = top;
		Item return_item = top->data;
		top = top->next;
		delete old_node;
		size--;
		return return_item;
	}
	else
	{
		cout << "The stack is empty!" << endl;
	}
};

node_stack::node_stack(const node_stack& other)
{
	if (other.top == nullptr)
	{
		top = nullptr;
		return;
	}
	size = other.size;
	top = new Node{ other.top->data, nullptr };
	Node* our_current = top;
	Node* other_current = other.top->next;
	for (int i = 0; i < size-1; i++)
	{
		our_current->next = new Node{ other_current->data, nullptr };
		other_current = other_current->next;
		our_current = our_current->next;
	}
};

node_stack& node_stack::operator =(const node_stack& other)
{
	if (this == &other) return *this;
	Node* del_node;
	for (int i = 0; i < size;i++)
	{
		del_node = top;
		top = top->next;
		delete del_node;
	}

	if (other.top == nullptr)
	{
		top = nullptr;
		return *this;
	}
	size = other.size;
	top = new Node{ other.top->data, nullptr };
	Node* our_current = top;
	Node* other_current = other.top->next;
	for (int i = 0; i < size - 1; i++)
	{
		our_current->next = new Node{ other_current->data, nullptr };
		other_current = other_current->next;
		our_current = our_current->next;
	}
	return *this;
};