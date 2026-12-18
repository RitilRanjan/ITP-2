#include "GameMode.h"
#include <iostream>

int main(){
    try{
        precompute();
        run_app(std::cin, std::cout, "games");
    }catch(const std::exception& e){
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
