#include <iostream>
namespace  my_space
{
    namespace Luna
    {
        int rand = 1;

        int Add(int left, int right)
        {
            return left + right;
        }
    }

    namespace Lucia
    {
        int rand = 2;

        int Add(int left, int right)
        {
            return (left + right) * 10;
        }
    }
}

int main()
{
    std::cout << my_space::Luna::rand << '\n';
    std::cout << my_space::Lucia::rand << '\n';

    std::cout << my_space::Luna::Add(1, 2) << '\n';
    std::cout << my_space::Lucia::Add(1, 2) << '\n';

    return 0;
}
