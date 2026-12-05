/*

erst mal die basics

*/
#include <vector> //dynamische grösse
#include <array> //feste länge
#include <string>
#include <iostream>


class Basics
{
    //MEMBER VARIABLEN
    int anzahl{1}; //direkt initialisierung
    const bool aktiv{true}; //const 
    int* daten;
    size_t groesse;

    std::string text;

    //bei verbinde muss return verwendet werden
    enum class [[nodiscard]] Status {OK, FEHLER};



    //c array, fixed size
    int c_arr[3] = {1, 2, 3};

    //sicherer ersatz für array, fixed size
    std::array<int, 3> stat_arr = {1, 2, 3};

    //dynamisch
    std::vector<int> dynamisch = {1, 2, 3};
    
    public:
        //constructor
        Basics(size_t g) : daten{new int[g]}, groesse{g}
        {
            std::cout << "erstellt";
        }
    
        //destructor
        ~Basics()
        {
            std::cout << text;
        }

        //copy constructor
        //z.b. bei puffer b = A, puffer c(a), function(a)
        /* 
            Aufgabe: Alle Werte von other übernehmen. Hat other einen Pointer auf dynamischen Speicher, 
            musst du neuen Speicher reservieren und die Inhalte kopieren (Deep Copy). Würdest du nur den 
            Pointer kopieren (Shallow Copy), würden beide Objekte auf denselben Speicher zeigen – 
            und beim Zerstören würde derselbe Speicher zweimal gelöscht werden (Programmabsturz / Double Free)
        */
        Basics(const Basics& other) : daten{new int[other.groesse]}, groesse{other.groesse}
        {
            for (size_t i = 0; i < groesse; i++)
            {
                daten[i] = other.daten[i];
            }
        }


        //copy assignment operator
        //z.b. wenn ein bereits existierendes objekt mit einem wert von einem anderen überschrieben wird --> b = a
        Basics& operator=(const Basics& other)
        {
            if (this == &other) //falls a = a;
            {
                return *this;
            }

            //free old memory
            delete[] daten;

            //copy data
            groesse = other.groesse;
            daten = new int[groesse];
            for (size_t i = 0; i < groesse; i++)
            {
                daten[i] = other.daten[i];
            }

            //return auf sich selbst falls a = b = c
            return *this;
        }

        /*
            & -> lvalues
            && -> rvalues -> temp -> Basics(10) und nicht a = Basics(10)
            : --> initialisierung
            MOVE constructor
            Basics b = std::move(a); //std::move(a) == static_cast<Basics&&>(a) -> ein ein cast
            hier kein new 
            
            Puffer c = std::move(a);
        */
        Basics(Basics&& other) noexcept : daten{other.daten}, groesse{other.groesse}
        {
            other.daten = nullptr; //wichtig den pointer wegnehmen sonst wird der pointer im destructor gelöscht, auch vom verschobenen objekt
            other.groesse = 0;
        }


        /*
            move assignment operator
            unterschied zu obigen move constructor: objekt wurde bereits initialsiert 

            b = std::move(a);
        */
        Basics& operator=(Basics&& other) noexcept
        {
            if (this == &other) return *this;

            delete[] daten;
            daten = other.daten;
            groesse = other.groesse;

            other.daten = nullptr;
            other.groesse = 0;
            return *this;
        }





    int main()
    {
        dynamisch.push_back(4);


        //referenzen, alias
        int wert = 42;
    
        //refernezn auf wert
        int& ref = wert;
        //ändert direkt wert
        ref = 100;


        //pointer, speicheradresse
        int* ptr = &wert; //& holt die adresse
        *ptr = 200; //greift auf wert zu



       

        //call by reference, original wird verändert
        

        //mit void nodiscard unterdrücken
        (void)berechne(wert);


        return 0;
    }


     //functions
    int addiere(int a, int b)
    {
        return a + b;
    }

    void verdopple(int& x)
    {
        x *= 2;
    }


    void printtext(const std::string& text)
    {
        //text += "asdf"; //compiler fehler weil const
    }

    //nodiscard --> return muss verwendet werden
    [[nodiscard]] int berechne(int betrag)
    {
        return betrag * 0.1;
    }


    
    Status verbinde()
    {
        return Status::FEHLER;
    }


};