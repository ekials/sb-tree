#pragma once
#include <vector>
#include <cstdint>
using namespace std;
struct Parametros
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

struct Estadisticas 
{
    long long distCentros = 0;
    long long distVectores = 0;
    int hojasValidas = 0;    
};

struct SBTree
{
    int N = 0;
    int d = 0;
    int dc = 0; 

    Parametros p;
    vector<float> vectores;
    vector <int> ids;
    
    vector <Nodo> nodos;
    vector <float> centros, radios;
};