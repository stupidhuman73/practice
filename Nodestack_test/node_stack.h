#pragma once

typedef int Item;

struct Node {
	Item data;
	Node* next;
};

class node_stack 
{
public:
	node_stack();
	~node_stack();
	void push(Item item);
	Item pop();
	Item readTop() const;
	bool isEmpty() const;
	node_stack(const node_stack& other);
	node_stack& operator =(const node_stack& other);
	
	
private:
	Node* top;
	int size;

};