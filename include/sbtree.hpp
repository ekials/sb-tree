#pragma once
#include <vector>
#include <cstdint>

struct parametros
{
    int b = 8;
    int m = 64;
    float eps = 0.0f;
    int iterKmeans = 10;
    uint64_t semilla = 42;
};

struct Nodo
{
    int primerHijo, nroHijos, inicio, cantidad; 
};
