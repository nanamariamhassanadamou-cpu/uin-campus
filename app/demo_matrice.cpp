#include "uincampus/matrice.hpp"

#include <iostream>

int main() {
    const uin::Matrice notes{
        {12.0, 15.0, 9.0},
        {14.0, 11.0, 16.0},
        {8.0, 10.0, 12.0},
        {17.0, 13.5, 15.0},
    };
    const uin::Matrice coefficients{{4.0}, {3.0}, {2.0}};
    constexpr double sommeCoefficients{4.0 + 3.0 + 2.0};
    const uin::Matrice moyennes = (notes * coefficients) * (1.0 / sommeCoefficients);

    std::cout << "Notes :\n" << notes;
    std::cout << "Moyennes pondérées :\n" << moyennes;
    return 0;
}
