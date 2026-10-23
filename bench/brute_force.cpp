#include <bits/stdc++.h>
using namespace std;

float distancia (float* a, float* b, int d)
{
    float s = 0;
    for(int i = 0; i < d; i++) s += (a[i] - b[i]) * (a[i] - b[i]);
    return s;
}

bool leer(const string& path, vector<float>& v, int& n, int& d) 
{
    FILE* f = fopen(path.c_str(), "rb");
    if(!f) return false;
    fread(&n, 4, 1, f);
    fread(&d, 4, 1, f);
    v.resize(n * d);
    fread(v.data(), sizeof(float), n * d, f);
    fclose(f);
    return true;
}


int main(int argc, char** argv) 
{
    if(argc < 2) 
    {
        cout << "dame la carpeta\n";
        return 1;
    }
    string dir = argv[1];

    vector<float> train, test;
    int ntr, d, nte, d2;

    if(!leer(dir + "/train.bin", train, ntr, d) ||  !leer(dir + "/test.bin", test, nte, d2)) 
    {
        cout << "no leer bin\n";
        return 1;
    }

    int N = min(100000, ntr);
    int NQ = min(1000, nte);
    int k = 10;

    cout << "train =" << ntr << " test =" << nte << " d =" << d << endl;

    auto start = chrono::steady_clock::now();

    for(int q = 0; q < NQ; q++) 
    {
        vector<pair<float,int>> candidatos;
        for(int i = 0; i < N; i++) 
        {
            float dist = distancia(&train[i * d], &test[q * d], d);
            candidatos.push_back({dist, i});
        }
        sort(candidatos.begin(), candidatos.end());
    }

    double seg = chrono::duration<double>(chrono::steady_clock::now() - start).count();
    cout << "tiempo total: " << seg << endl;
    cout << "ms por consulta: " << (seg / NQ) * 1000 << endl;

    return 0;
}