#pragma once
#include<iostream>
using namespace std;
typedef int Item;

struct Node {
	Item data;
	Node* next = nullptr;
	Node* prev = nullptr;
};

class node_list
{

public:
	node_list();
	~node_list();
	void append(const Item item);
	Item pop(int num = -1);
	node_list(const node_list& other);
	node_list& operator =(const node_list& other);
	Item& operator [](int num);
	const Item& operator [](int num)const;
	void reverse();
	friend ostream& operator<<(ostream& os, const node_list& list);
	friend int len(node_list& list);

private:
	bool isEmpty() const;
	Node* top;
	Node* bottom;
	int size;
};