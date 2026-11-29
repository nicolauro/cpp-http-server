/*

erst mal die basics

*/
#include <vector> //dynamische grösse
#include <array> //feste länge


class Basics
{
    //MEMBER VARIABLEN
    int anzahl{1}; //direkt initialisierung
    const bool aktiv{true}; //const 


    //c array, fixed size
    int c_arr[3] = {1, 2, 3};

    //sicherer ersatz für array, fixed size
    std::array<int, 3> stat_arr = {1, 2, 3};

    //dynamisch
    std::vector<int> dynamisch = {1, 2, 3};
    
    
    int main()
    {
        dynamisch.push_back(4);

    }

    
};