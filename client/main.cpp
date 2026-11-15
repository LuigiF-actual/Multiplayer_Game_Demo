#include <iostream>


int num()
{
    return 1;
}

class Evil
{

private:
    int evil;
};


int main()
{
    int a;
    num();

	std::cout << "Hello From client\n";
}