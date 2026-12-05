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

