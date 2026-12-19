#include <iostream>
#include <vector>
#include <list>
int main() {}

std::vector<int> fold(const std::vector<int>& v) {
	std::vector<int> result;
	for (auto C = v.begin(); C != v.end();++C) 
	{
		if (*C % 2 == 0) 
		{
			result.push_back(*C);
		}
	}
	return result;

}
std::list<int> g(const std::list<int> list1,const int y) {
	std::list<int>result;
	for (auto A = list1.begin(); A != list1.end();++A)
	{
		if (*A != y) 
		{
			result.push_front(*A);
		}
	}
	return result;
}


