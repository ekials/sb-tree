#include <bits/stdc++.h>
using namespace std;

float distancia(const float* a, const float* b, int d)
{
    float s = 0;
    for (int i = 0; i < d; i++)
    {
        float t = a[i] - b[i];
        s += t * t;
    }
    return s;
}

template <class T>
bool leer(const string& path, vector<T>& v, int& n, int& d)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    if (fread(&n, 4, 1, f) != 1 || fread(&d, 4, 1, f) != 1)
    {
        fclose(f);
        return false;
    }
    v.resize((size_t)n * d);
    size_t leidos = fread(v.data(), sizeof(T), v.size(), f);
    fclose(f);
    return leidos == v.size();
}

vector<int> vecinos_exactos(const float* train, int N, int d, const float* q, int k)
{
    vector<pair<float, int>> candidatos;
    candidatos.reserve(N);

    for (int i = 0; i < N; i++) candidatos.push_back({distancia(train + (size_t)i * d, q, d), i});
    
    partial_sort(candidatos.begin(), candidatos.begin() + k, candidatos.end());
    vector<int> ids(k);

    for (int j = 0; j < k; j++) ids[j] = candidatos[j].second;
    
    return ids;
}

double recall(const vector<int>& encontrados, const int* verdad, int k)
{
    int aciertos = 0;
    for (int a : encontrados)
    {
        for (int j = 0; j < k; j++)
        {
            if (a == verdad[j])
            {
                aciertos++;
                break;
            }
    
        }
    }
    return (double)aciertos / k;
}

int main(int argc, char** argv)
{
    if (argc < 2) return 1;
    
    string dir = argv[1];
    vector<float> train, test;
    vector<int> vecinos;
    int ntr, d, nte, d2, nnb, kk;

    if (!leer(dir + "/train.bin", train, ntr, d) || !leer(dir + "/test.bin", test, nte, d2))
    {
        cout << "no leer\n";
        return 1;
    }

    if (d != d2)
    {
        cout << "trein y test distinta dimension \n";
        return 1;
    }
    bool hay_vecinos = leer(dir + "/neighbors.bin", vecinos, nnb, kk);
    int N  = min(argc > 2 ? atoi(argv[2]) : 100000, ntr);
    int NQ = min(argc > 3 ? atoi(argv[3]) : 1000, nte);
    int k  = min(argc > 4 ? atoi(argv[4]) : 10, N);
    cout << "train = " << ntr << "  test = " << nte << "  d = " << d << endl;
    cout << "usando N = " << N << "  NQ = " << NQ << "  k = " << k << endl;
   
    bool comparar = hay_vecinos && N == ntr && k <= kk;
    double suma_recall = 0;
    auto inicio = chrono::steady_clock::now();


    for (int q = 0; q < NQ; q++)
    {
        vector<int> res = vecinos_exactos(train.data(), N, d, test.data() + (size_t)q * d, k);
        if (comparar) suma_recall += recall(res, vecinos.data() + (size_t)q * kk, k);
    }
    
    double seg = chrono::duration<double>(chrono::steady_clock::now() - inicio).count();
    cout << "tiempo total: " << seg << " s" << endl;
    cout << "ms por consulta: " << (seg / NQ) * 1000 << endl;
    if (comparar) cout << "recall@" << k << " contra neighbors.bin: " << suma_recall / NQ << endl;

    return 0;

}