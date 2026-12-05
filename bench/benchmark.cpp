#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>
#include "sbtree.hpp"
#include <usearch/index_dense.hpp>
using namespace std;

const uint64_t SEMILLA = 42;

bool leer_filas(const string& rutita, int filas, vector<float>& v, int& d)
{
    FILE* f = fopen(rutita.c_str(), "rb");
    if (!f)
    {
        return false;
    }
    int n;

    if (fread(&n, 4, 1, f) != 1 || fread(&d, 4, 1, f) != 1)
    {
        fclose(f);
        return false;
    }
    filas = min(filas, n);
    v.resize((size_t) filas *d);
    size_t leidos = fread(v.data(), sizeof(float), v.size(), f);

    fclose(f);
    return leidos == v.size();
}

using Reloj = chrono::steady_clock;
using Indice = unum::usearch::index_dense_t;

const int VECINOS = 50;
const int CONSULTAS = 50;
const int REPETICIONES = 30;
const double META = 0.95;

double mediana(vector<double> v)
{
    sort(v.begin(), v.end());
    size_t mitad = v.size() / 2;
    if (v.size() % 2 == 1) return v[mitad];

    return (v[mitad - 1] + v[mitad]) / 2;
}

int siguiente(int v)
{
    return max(v + 1, (int)(v * 1.1 + 0.5));
}

int main(int argc, char** argv)
{
    if (argc < 5)
    {
        printf("faltan argumentoss\n");
        return 1;
    }
    const string datos = argv[1];
    const string dataset = argv[2];
    const string metodo = argv[3];
    const string salida = string(argv[4]) + "/";
    int N = 0;
    
    if (argc > 5)  N = atoi(argv[5]);
    
    if (N <= 0)
    {
        N = INT_MAX;
    }

    int fijo = 0;
    if (argc > 6)  fijo = atoi(argv[6]);

#ifdef USEARCH_SBTREE
    if (metodo != "sbtree")
    {
        printf("este programa solo corre sbtree\n");
        return 1;
    }

    const string nombre = "nprobe";
    int parametro = 8;
#else
    if (metodo != "hnsw" && metodo != "hnsw_u8")
    {
        printf("metodo desconocido: %s\n", metodo.c_str());
        return 1;
    }
    const string nombre = "ef";
    int parametro = VECINOS;
#endif
    const bool en_u8 = metodo == "hnsw_u8";

    vector<float> train;
    int d;
    if (!leer_filas(datos + "/train.bin", N, train, d))
    {
        printf("no se pudo leer %s/train.bin\n", datos.c_str());
        return 1;
    }

    N = (int)train.size() / d;

    vector<uint8_t> train_u8;
    if (en_u8)
    {
        train_u8.resize(train.size());
        if (!a_uint8_exacto(train.data(), (int)train.size(), train_u8.data()))
        {
            printf("%s no son enteros entre 0 y 255\n", dataset.c_str());
            return 1;
        }
    }

    vector<int> orden(N);
    for(int i = 0; i < N; i++)
    {
        orden[i] = i;
    }
    mt19937_64 generador(SEMILLA);

    for (int i = 0; i < CONSULTAS; i++)
    {
        swap(orden[i], orden[i + azar_entero(generador, N - i)]);
    }

    const vector<int> consultas(orden.begin(),orden.begin() + CONSULTAS);
    vector<int>().swap(orden);

    FILE* archivo = fopen((salida + "verdad_" + dataset + ".txt").c_str(), "w");
    if (!archivo)
    {
        printf("no se pudo escribir en %s\n", salida.c_str());
        return 1;
    }

    vector<set<int>> verdad(CONSULTAS);
    vector<pair<double, int>> distancias(N);

    for (int c = 0; c < CONSULTAS; c++)
    {
        const float* q = &train[(size_t)consultas[c] * d];
        for (int i = 0; i < N; i++)
        {
            const float* x = &train[(size_t)i * d];
            double suma = 0;
            for (int k = 0; k < d; k++)
            {
                double resta = (double)x[k] - q[k];
                suma += resta * resta;
            }
            distancias[i] = {suma, i};
        }

        partial_sort(distancias.begin(), distancias.begin() + VECINOS, distancias.end());
        
        for (int i = 0; i < VECINOS; i++)
        {
            verdad[c].insert(distancias[i].second);
            if (i == 0) fprintf(archivo, "%d", distancias[i].second);
           
            else fprintf(archivo, " %d", distancias[i].second);
        }
        fprintf(archivo, "\n");
    }
    fclose(archivo);
    vector<pair<double, int>>().swap(distancias);

    using namespace unum::usearch;
    scalar_kind_t tipo = scalar_kind_t::f32_k;
    if (en_u8)
        tipo = scalar_kind_t::u8_k;
    metric_punned_t metrica((size_t)d, metric_kind_t::l2sq_k, tipo);
    index_dense_config_t configuracion;
    configuracion.validate();
    auto estado = Indice::make(metrica, configuracion);
    if (!estado)
    {
        printf("no se pudo crear el indice: %s\n", estado.error.release());
        return 1;
    }
    Indice indice = move(estado.index);
    indice.reserve(index_limits_t((size_t)N, 1));

#ifndef USEARCH_SBTREE
    auto agregar = [&](int i)
    {
        if (en_u8) return indice.add((Indice::vector_key_t)i, &train_u8[(size_t)i * d], 0);
       
        return indice.add((Indice::vector_key_t)i, &train[(size_t)i * d], 0);
    };
#endif

    auto inicio = Reloj::now();
    for (int i = 0; i < N; i++)
    {
#ifdef USEARCH_SBTREE
        auto r = indice.add((Indice::vector_key_t)i, &train[(size_t)i * d], 0);
#else
        
        auto r = agregar(i);

#endif
        if(!r)
        {
            printf("fallo al agregar el vector %d: %s\n", i, r.error.release());
            return 1;
        }
    }
    const double indexado = chrono::duration<double>(Reloj::now() - inicio).count();
    
    if (indice.size() != (size_t)N)
    {
        printf("el indice tiene %zu puntos, se esperaban %d\n", indice.size(), N);
        return 1;
    }
    const double memoria = indice.memory_usage() / 1048576.0;

    vector<vector<Indice::vector_key_t>> vecinos(CONSULTAS);
    volatile long long sumidero = 0;
    double recall = 0;
    double consulta = 0;

#ifndef USEARCH_SBTREE
    auto buscar = [&](size_t fila)
    {
        if (en_u8)  return indice.search(&train_u8[fila], (size_t)VECINOS,0);
        return indice.search(&train[fila], (size_t)VECINOS, 0);
    };
#endif

    auto evaluar = [&](int valor)
    {
        indice.change_expansion_search((size_t)valor);
        vector<double> promedios;
        for (int vez = -1; vez < REPETICIONES; vez++)
        {
            double suma = 0;
            for (int c = 0; c < CONSULTAS; c++)
            {
                const size_t fila = (size_t)consultas[c] * d;
                auto antes = Reloj::now();

                #ifdef USEARCH_SBTREE
                    auto resultado = indice.search(&train[fila], (size_t)VECINOS, 0);

                #else
                auto resultado = buscar(fila);

                #endif
                suma += chrono::duration<double, milli>(Reloj::now() - antes).count();
                
                if(vez < 0)
                {
                    vecinos[c].resize(resultado.size());
                    resultado.dump_to(vecinos[c].data());
                }
                if (!resultado.empty())  sumidero += (long long)resultado[0].member.key;
            }
            if (vez >= 0)
            {
                promedios.push_back(suma / CONSULTAS);
            }
        }
        consulta = mediana(promedios);
        int aciertos = 0;
       
        for (int c = 0; c < CONSULTAS; c++)
        {
            for (auto clave : vecinos[c])
            {
                aciertos += (int)verdad[c].count((int)clave);
            }
        }
        recall = (double)aciertos / (CONSULTAS * VECINOS);
    };

    if (fijo > 0)
    {
        parametro = fijo;
        evaluar(parametro);
    }
    else
    {
        evaluar (parametro);
        while (recall< META && siguiente(parametro) <= N)
        {
            parametro = siguiente(parametro);
            evaluar(parametro);
        }
    }

    archivo = fopen((salida + "vecinos_" + metodo + "_" + dataset + ".txt").c_str(), "w");
    for (int c = 0; c < CONSULTAS; c++)
    {
        for (size_t i = 0; i < vecinos[c].size(); i++)
        {
            if (i == 0) fprintf(archivo, "%d", (int)vecinos[c][i]);

            else fprintf(archivo, " %d", (int)vecinos[c][i]);

        }
        fprintf(archivo, "\n");
    }
    fclose(archivo);

    archivo = fopen((salida + metodo + "_" + dataset + ".csv").c_str(), "w");
    fprintf(archivo, "metodo,parametro,recall_at_50,indexado_s,consulta_ms,memoria_mb\n");
    fprintf(archivo, "%s,%s=%d,%.4f,%.3f,%.5f,%.2f\n", metodo.c_str(), nombre.c_str(), parametro, recall, indexado, consulta, memoria);
    fclose(archivo);

    printf("%s %s=%d recall=%.4f indexado=%.1fs consulta_prom=%.3fms\n", metodo.c_str(), nombre.c_str(), parametro, recall, indexado, consulta);
    if (fijo <= 0 && recall < META)
    {
        printf("no llego a recall %.2f\n", META);
    }
    return 0;
}