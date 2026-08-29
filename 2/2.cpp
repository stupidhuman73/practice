#include <iostream>
using namespace std;

int main()
{
	int	marks[3][3] =
	{
		{100,100,100},
		{ 90,50,100 },
		{ 60,70,80 }
	};

	int mark = 0;

	for (int i = 0;i < 3;i++)
	{
		mark = 0;
		for (int j = 0;j < 3;j++)
		{
			mark += marks[i][j];
		}
		cout << "第 " << i + 1 << " 个人的总分是 " << mark << endl;
	}
	system("pause");
	return 0;
}