#include <iostream>
using namespace std;
#include <string>

struct student
{
	string name;
	int age;
	int score;
};

struct teacher
{
	string name;
	struct student stu[5];
};
void fill_teacher(struct teacher t[], int len)
{
	for (int i = 0; i < len; i++)
	{
		t[i].name = "Teacher" + to_string(i + 1);
		for (int j = 0; j < 5; j++)
		{
			t[i].stu[j].name = "Teacher" + to_string(i + 1) + "'s Student" + to_string(j + 1);
			t[i].stu[j].age = 18;
			t[i].stu[j].score = 60 + j * 9;
		}
	}
}
void print_teacher(struct teacher t[], int len)
{
	for (int i = 0; i < len; i++)
	{
		cout << "Teacher Name: " << t[i].name << endl;
		for (int j = 0; j < 5; j++)
		{
			cout << "Student Name: " << t[i].stu[j].name << ", Age: " << t[i].stu[j].age << ", Score: " << t[i].stu[j].score << endl;
		}
	}
}
int main()
{
	struct teacher teachers[3];
	fill_teacher(teachers, 3);
	print_teacher(teachers, 3);

	system("pause");
	return 0;
}