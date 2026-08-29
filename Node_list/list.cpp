#include "node_list.h"
#include<iostream>
using namespace std;

node_list::node_list() {
	top = nullptr;
	bottom = nullptr;
	size = 0;
};
node_list::~node_list() {
	Node* del_node;
	for (int i = 0; i < size;i++)
	{
		del_node = top;
		top = top->next;
		delete del_node;
	}
}
bool node_list::isEmpty() const
{
	return size == 0;
};
void node_list::append(const Item item)
{
	Node* new_node;
	new_node = new Node;
	new_node->data = item;
	new_node->next = top;
	new_node->prev = nullptr;
	if (top != nullptr)
	{
		top->prev = new_node;
	}
	else
	{
		bottom = new_node;
	}
	top = new_node;
	size++;
};
Item node_list::pop(int num)
{
	if (num > size - 1 || num < -size)
	{
		cout << "out of maxium" << endl;
		throw out_of_range("index out of range");
	}
	else if (num < 0)
	{
		num+=size;
	}
	Node* returnNode = bottom;
	for (int i = 0; i < num; i++)
	{
		returnNode = returnNode->prev;
	}
	if (returnNode->prev != nullptr)
	{

		returnNode->prev->next = returnNode->next;
	}
	else
	{
		top = returnNode->next;
	}
	if (returnNode->next != nullptr)
	{
		returnNode->next->prev = returnNode->prev;
	}
	else
	{
		bottom = returnNode->prev;
	}
	int returnValue = returnNode->data;
	delete returnNode;
	size--;
	return returnValue;
};

node_list::node_list(const node_list& other)
{
	if (other.top == nullptr)
	{
		top = nullptr;
		bottom = nullptr;
		size = 0;
		return;
	}
	size = other.size;
	top = new Node{ other.top->data, nullptr, nullptr };
	Node* our_current = top;
	Node* other_current = other.top->next;
	while(other_current!= nullptr)
	{
		our_current->next = new Node{ other_current->data, nullptr, our_current };
		other_current = other_current->next;
		our_current = our_current->next;
	}
	bottom = our_current;
	return;
};

node_list& node_list::operator =(const node_list& other)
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
		bottom = nullptr;
		size = 0;
		return *this;
	}
	size = other.size;
	top = new Node{ other.top->data, nullptr, nullptr };
	Node* our_current = top;
	Node* other_current = other.top->next;
	while(other_current != nullptr)
	{
		our_current->next = new Node{ other_current->data, nullptr ,our_current};
		other_current = other_current->next;
		our_current = our_current->next;
	}
	bottom = our_current;
	return *this;
};



Item& node_list::operator[](int num)
{
	int tempoary_num;
	if (num > size - 1 || num < -size)
	{
		cout << "out of maxium" << endl;
		throw out_of_range("index out of range");
	}
	else if(num < 0)
	{
		tempoary_num = size+num;
	}
	else
	{
		tempoary_num = num;
	}
	Node* returnNode = bottom;
	for (int i = 0; i < tempoary_num; i++)
	{
		returnNode = returnNode->prev;
	}
	return returnNode->data;
};

const Item& node_list::operator[](int num)const
{
	if (num > size - 1 || num < 0)
	{
		cout << "out of maxium" << endl;
		throw out_of_range("index out of range");
	}
	Node* returnNode = bottom;
	for (int i = 0; i < num; i++)
	{
		returnNode = returnNode->prev;
	}
	return returnNode->data;
};
ostream& operator<<(ostream& os, const node_list& list)
{
	os << "[";
	Node* interate_node = list.bottom;   
	for (int i = 0; i < list.size; i++)  
	{
		os << " " << interate_node->data;
		if (interate_node->prev != nullptr) { os << ","; }  
		interate_node = interate_node->prev;
	}
	os << " ]";
	return os;
}

int len(node_list& list)
{
	return list.size;
}

void node_list::reverse()
{
	node_list temp_list;
	for (int i = size-1; i >= 0; i--)
	{
		temp_list.append((*this)[i]);
	}
	*this = temp_list;
};