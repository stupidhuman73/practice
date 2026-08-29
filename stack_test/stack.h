#pragma once
typedef int Item;


class stack
{
public:
	bool isEmpty() const;
	bool isFull() const;
	void push(const Item& item);
	Item pop();
	Item readTop() const;
	stack(int capacity =10);
	~stack();
private:
	void resize(int newSize);
	Item *items;
	Item top;
	int max;
	int num = 0;


};