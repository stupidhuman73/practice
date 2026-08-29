#include<iostream>
using namespace std;
#include<string>

struct hero
{
	string name;
	int age;
	string sex;
};

int main()
{
	hero heroes[5] =
	{
		{"Áõ±¸",23,"ÄĞ"},
		{"¹ØÓğ",25,"ÄĞ"},
		{"ÕÅ·É",24,"ÄĞ"},
		{"ÕÔÔÆ",22,"ÄĞ"},
		{"»ÆÖÒ",30,"ÄĞ"}
	};
	hero use;

	for (int i = 0;i < 5;i++)
	{
		for (int j = 0; j < 5 - i - 1; j++)
		{
			if (heroes[j].age > heroes[j + 1].age)
			{
				use = heroes[j];
				heroes[j] = heroes[j + 1];
				heroes[j + 1] = use;
			}
		}
		
	}
	for (int i = 0;i < 5;i++)
	{
		cout << heroes[i].name << "\t " << heroes[i].age << "\t " << heroes[i].sex << endl;
	}
	system("pause");
	return 0;
	
}