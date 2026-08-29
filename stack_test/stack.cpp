#include "stack.h"
#include<iostream>
using namespace std;


bool stack :: isEmpty() const
{
	return num == 0;
};
bool stack::isFull() const
{
	return num == max;
};
void stack::push(const Item& item)
{
	switch (isFull())
	{
	case true:
	{resize(max * 2);}
	case false:
	{	items[num] = item;
		top = item;
		num++;
		break;
	}
	}
};
Item stack::pop()
{
	if (isEmpty())
	{
		cout << "stack is empty" << endl;
	}
	else
	{
		num--;
		top = items[num-1];
		return items[num];
	}
};
Item stack::readTop() const
{
	if (isEmpty())
	{
		cout << "stack is empty" << endl;
	}
	else
		return top;
};
stack::stack(int capacity)
{
	max = capacity;
	items = new Item[max];
}
stack::~stack()
{
	delete[] items;
}
void stack::resize(int newSize)
{
	if (newSize > max)
	{
		max = newSize;
		Item* newItems = new Item[max];
		for (int i = 0; i < num; i++)
		{
			newItems[i] = items[i];
		}
		delete[] items;
		items = newItems;
	}
}


