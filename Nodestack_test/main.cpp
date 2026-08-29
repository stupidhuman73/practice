#include "node_stack.h"
#include<iostream>
using namespace std;

int main()
{
	node_stack s;
	s.pop();
	s.push(9);
	s.push(10);
	cout<< s.readTop() << endl;
	cout << s.pop() << endl;
	node_stack s2 = s;
	cout << s2.pop() << endl;
	s2.pop();
	s2.push(12);
	node_stack s3;
	s3 = s2;
	cout << s3.pop() << endl;
}