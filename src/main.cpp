#include "Shell.h"

#include <iostream>

int main()
{
    Shell shell(std::cin, std::cout, std::cerr);
    shell.run();
    return 0;
}
