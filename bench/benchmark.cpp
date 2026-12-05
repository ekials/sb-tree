#include "comun.hpp"
#include <usearch/index_dense.hpp>
#include <algorithm>
#include <chrono>
#include <climits>
#include <set>
using namespace std;
using Reloj = chrono::steady_clock;
using Indice = unum::usearch::index_dense_t;

const int VECINOS = 50;
const int CONSULTAS = 50;
const int REPETICIONES = 30;
const double META = 0.95;
const string CARPETA_DEFECTO = "results/pruebas/";

double mediana(vector<double> v)
{
    sort(v.begin(), v.end());
    size_t mitad = v.size() / 2;
    return v.size() % 2 ? v[mitad] : (v[mitad - 1] + v[mitad]) / 2;
}

int siguiente(int v)
{
    return max(v + 1, (int)(v * 1.1 + 0.5));
}

int main(int argc, char** argv)
{
    return 0;
}