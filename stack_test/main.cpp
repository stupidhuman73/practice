#include<iostream>
using namespace std;
#include "stack.h"

int main()
{
	stack s;
	cout << s.isEmpty() << " " << s.isFull() << endl;
	s.pop();
	s.push(1);
	s.push(2);
	cout << s.readTop() << endl;
	cout << s.pop() << endl;
	cout << s.readTop() << endl;
	cout << s.isEmpty() << " " << s.isFull() << endl;
	s.push(2);
	s.push(2);
	s.push(2);
	s.push(2);
	s.push(2);
	s.push(2);
	s.push(2);
	s.push(2);
	s.push(2);

	cout << s.isEmpty() << " " << s.isFull() << endl;
	s.push(9);
	s.push(9);
	s.push(9);
	s.push(9);
	s.push(9);
	s.push(9);
	s.push(9);
	s.push(9);
	s.push(9);
	s.push(90);

	cout << s.readTop() << endl;
	cout << s.isEmpty() << " " << s.isFull() << endl;
	system("pause");
	return 0;
}