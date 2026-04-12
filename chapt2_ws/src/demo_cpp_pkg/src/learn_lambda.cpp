#include <iostream>
#include <algorithm>

int main()
{
             //[捕获列表](参数)->返回值{函数体}
    auto add = [](int a,int b) -> int{return a+b;};
    int sum = add(200,50);
    auto print_sum =[sum]()->void    
    {
        std::cout<<sum<<std::endl;

    };
    print_sum();


    return 0;
}