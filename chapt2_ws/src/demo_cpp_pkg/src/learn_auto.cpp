#include "iostream"

int main()
{
    //auto自动类型推导，根据右边自动推导左边的类型
    auto x=5;
    auto y=3.14f;
    auto z='a';

    std::cout<<x<<std::endl;
    std::cout<<y<<std::endl;
    std::cout<<z<<std::endl;
   
    return 0;
}