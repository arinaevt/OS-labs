#include "contract.h"
#include <math.h>

float cos_derivative(float a, float dx){
    return (cos(a + dx) - cos(a)) / dx;
}

int gcd(int a, int b){
    while(b != 0){
        int temp = b;
        b = a % b;
        a = temp;
    }
    return a;
}