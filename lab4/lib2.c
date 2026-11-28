#include "contract.h"
#include <math.h>

float cos_derivative(float a, float dx){
    return (cos(a + dx) - cos(a - dx)) / (2 * dx);
}

int gcd(int a, int b){
    int min = (a < b)? a : b;
    for(int d = min; d > 0; d--){
        if(a % d == 0 && b % d == 0){
            return d;
        }
    }
}