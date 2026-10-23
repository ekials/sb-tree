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


int main ()
{
    int N = 100000;
    int NQ = 1000;
    int d = 128;
    int k = 10;

    vector <float> train(N * d);
    vector <float>  test(NQ * d);

    cout << "solo pruebo logiquita\n";

    for(int q=0; q < NQ; q++) 
   {
        vector<pair<float,int>> candidatos;

        for(int i = 0; i < N; i++) 
        {
            float dist = distancia(&train[i * d], &test[q * d], d);
            candidatos.push_back({dist, i});
        }
        sort(candidatos.begin(), candidatos.end()); 
        if(q < 3) 
        {
            cout << "Query " << q << " vecinos: ";
            for(int j = 0; j < k; j++) cout << candidatos[j].second << " ";
            cout << endl;
        }
    }


    return 0;
}