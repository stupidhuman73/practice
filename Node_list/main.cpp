#include<iostream>
#include "node_list.h"
using namespace std;
int main()
{
	node_list list1;
	list1.append(99);
	cout << list1[0] << endl;
	cout << len(list1) << endl;
	list1[0] = 22;
	cout << list1.pop() << endl;
	cout << len(list1) << endl;
	for (int i = 1; i <= 5; i++)
	{
		list1.append(i);
	}

	node_list list2 = list1;
	node_list list3;
	list3.append(3);
	list3 = list1;
	cout << list1 << endl << list2 << endl << list3 << endl;
	list3.pop(2);
	list3.pop(-1);
	cout << list3 << endl;
	list3.reverse();
	cout << list3 << endl;
	system("PAUSE");
	return 0;
}