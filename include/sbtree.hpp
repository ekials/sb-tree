#pragma once
#include <vector>
#include <cstdint>
#include <cmath>
#include <random>
#include <algorithm>
#include <limits>
#include <queue>
#include <tuple>
using namespace std;

struct Params
{
    int b = 8;
    int m = 64;
    int iter_kmeans = 10;
    uint64_t semilla = 42;
    float rho = 0;
    float eps = 0;
    bool kmeans_esferico = false;
    bool orden_lb = false;
    // mio
    bool hojas_uint8 = false;
};

//ball tree
struct Nodo
{
    int primer_hijo = 0;
    int n_hijos = 0;
    int inicio = 0;
    int cantidad = 0;
};

struct Estadisticas
{
    int hojas_visitadas = 0;
};

inline float distancia2(const float* a, const float* b, int d)
{
    float s = 0;
    for (int i = 0; i < d; i++)
    {
        float t = a[i] - b[i];
        s += t * t;
    }
    return s;
}

inline float distancia_real(const float* a, const float* b, int d)
{
    return sqrt(distancia2(a, b, d));
}

// miop
inline float distancia2_u8(const uint8_t* a, const uint8_t* b, int d)
{
    int s = 0;
    for (int i = 0; i < d; i++)
    {
        int t = (int)a[i] - (int)b[i];
        s += t * t;
    }
    return (float)s;
}

inline bool a_uint8_exacto(const float* x, int d, uint8_t* salida)
{
    for (int i = 0; i < d; i++)
    {
        float v = x[i];
        if (!(v >= 0.0f && v <=255.0f) || v != floor(v))
        {
            return false;
        }
        salida[i] = (uint8_t)v;
    }
    return true;
}

inline int azar_entero(mt19937_64& rng, int n)
{
    return (int)(rng() % (uint64_t)n);
}

inline double azar_real(mt19937_64& rng)
{
    return (double)(rng() >> 11) * (1.0 / 9007199254740992.0);
}

// mio
inline vector<int> kmeans(const float* datos, int d, const vector<int>& grupo, int b, int iter_kmeans, uint64_t semilla, vector<float>& centros, float radio = 0)
{
    int n = (int)grupo.size();
    b = min(b, n);
    mt19937_64 rng(semilla);
    centros.assign((size_t)b * d, 0.0f);
    vector<int> asignacion(n, 0);
    if(b <= 0)
    {
        return asignacion;
    }

    auto vec = [&](int i) { return datos + (size_t)grupo[i] * d; };

    vector<double> mejor(n, numeric_limits<double>::max());
    int elegido = azar_entero(rng, n);
    for (int j = 0; j < b; j++)
    {
        copy(vec(elegido), vec(elegido) + d, centros.begin() + (size_t)j * d);
        double total = 0;
        for (int i = 0; i < n; i++)
        {
            mejor[i] = min(mejor[i], (double)distancia2(vec(i), &centros[(size_t)j * d], d));
            total += mejor[i];
        }
    
        if (j+ 1 == b)
        {
            break;
        }

        if(total <= 0)
        {
            elegido = azar_entero(rng, n);
            continue;
        }

        double objetivo = azar_real(rng) * total, acumulado = 0;
        elegido = n - 1;

        for (int i = 0; i < n; i++)
        {
            acumulado += mejor[i];
            if (acumulado > objetivo)
            {
                elegido = i;
                break;
            }
        }
    }

    vector<double> suma((size_t)b * d);
    vector<int> cuenta(b);
    vector<float> dist_al_centro(n);
    for (int it = 0; it < iter_kmeans; it++)
    {
        bool cambio = false;
        for (int i = 0; i < n; i++)
        {
            int mejor_j = 0;
            float mejor_dist = distancia2(vec(i), &centros[0], d);
            for (int j = 1; j < b; j++)
            {
                float dj = distancia2(vec(i), &centros[(size_t)j * d], d);
                if (dj < mejor_dist)
                {
                    mejor_dist = dj;
                    mejor_j = j;
                }
            }

            if (it == 0 || asignacion[i] != mejor_j)
            {
                cambio = true;
            }

            asignacion[i] = mejor_j;
            dist_al_centro[i] = mejor_dist;
        }

        fill(suma.begin(), suma.end(), 0.0);
        fill(cuenta.begin(), cuenta.end(), 0);

        for(int i = 0; i < n; i++)
        {
            cuenta[asignacion[i]]++;
            for (int k = 0; k < d; k++)
            {
                suma[(size_t)asignacion[i] * d + k] += vec(i)[k];
            }
        }
        bool hubo_vacio = false;
        for (int j = 0; j < b; j++)
        {
            if (cuenta[j] > 0)
            {
                for (int k = 0; k < d; k++)
                {
                    centros[(size_t)j * d + k] = (float)(suma[(size_t)j * d + k] / cuenta[j]);
                }
                if (radio >0)
                {
                    double norma = 0;
                    for (int k = 0; k < d; k++)
                    {
                        norma += (double)centros[(size_t)j * d + k] * centros[(size_t)j * d + k];
                    }

                    norma = sqrt(norma);
                    
                    if(norma > 0)
                    {
                        for (int k = 0; k < d; k++)
                        {
                            centros[(size_t)j * d + k] = (float)(centros[(size_t)j * d + k] * radio / norma);
                        }
                    }

                }
            }
            else
            {
                int lejos = (int)(max_element(dist_al_centro.begin(), dist_al_centro.end()) - dist_al_centro.begin());
                copy(vec(lejos), vec(lejos) + d, centros.begin() + (size_t)j * d);
                dist_al_centro[lejos] = 0;
                hubo_vacio = true;
            }
        }
        if (!cambio && !hubo_vacio)
        {
            break;
        }
    }
    return asignacion;
}

struct SBTree
{
    int N = 0;
    int d = 0;
    Params p;

    vector<float> vectores;
    vector<int> ids;

    vector<Nodo> nodos;
    vector<float> centros;
    vector<float> radios;

    vector<uint8_t> vectores_u8;

    vector<float> mu;
    float radio_esfera = 0;
    vector<float> normas2;
    vector<float> centros_esf;
    vector<float> radios_esf;

    bool cuantizar_uint8()
    {
        vectores_u8.clear();
        p.hojas_uint8 = false;
        vector<uint8_t> bytes((size_t)N * d);
        for (int i = 0; i < N; i++)
        {
            if (!a_uint8_exacto(&vectores[(size_t)i * d], d, &bytes[(size_t)i * d]))
            {
                return false;
            }
        }
        vectores_u8 = move(bytes);
        p.hojas_uint8 = true;
        return true;
    }

    // insp: proyeccion estereografica 
    double imagen(const float* x, float* salida) const
    {
        double n2 = 0;
        for (int k = 0; k < d; k++)
        {
            double t = (double)x[k] - mu[k];
            n2 += t * t;
        }
        double r2 = (double)radio_esfera * radio_esfera, den = n2 + r2, f = 2.0 * r2 / den;
        for (int k = 0; k < d; k++)
        {
            salida[k] = (float)(f * ((double)x[k] - mu[k]));
        }
        salida[d] = (float)(radio_esfera * (n2 - r2) / den);
        return n2;
    }

    float imagenes_esfera(const float* datos, vector<float>& imagenes)
    {
        int de = d + 1;
        vector<double> suma(d, 0.0);
        for (int i = 0; i < N; i++)
        {
            for (int k = 0; k < d; k++)
            {
                suma[k] += datos[(size_t)i * d + k];
            }
        }
        mu.resize(d);
        for (int k = 0; k < d; k++)
        {
            mu[k] = (float)(suma[k] / N);
        }
        double suma_n2 = 0;
        for (int i= 0; i < N; i++)
        {
            for(int k = 0; k < d; k++)
            {
                double t =(double)datos[(size_t)i * d + k] - mu[k];
                suma_n2 += t * t;
            }
        }
        double sigma = sqrt(suma_n2 / N);
        if (sigma <= 0)
        {
            sigma =1;
        }
        
        radio_esfera = (float)(p.rho * sigma);
        imagenes.resize((size_t)N * de);
        
        for (int i = 0; i < N; i++)
        {
            imagen(datos + (size_t)i * d, &imagenes[(size_t)i * de]);
        }

        return radio_esfera;
    }

    void proyectar()
    {
        int de = d + 1;
        vector<double> suma(de, 0.0);
        for (int i = 0; i < N; i++)
        {
            for (int k = 0; k < d; k++)
            {
                suma[k] += vectores[(size_t)i * d + k];
            }
        }
        mu.resize(d);
        for (int k = 0; k < d; k++)
        {
            mu[k] = (float)(suma[k] / N);
        }
        
        normas2.resize(N);
        double suma_n2 = 0;


        for (int i = 0; i < N; i++)
        {
            double n2 = 0;
            for (int k = 0; k < d; k++)
            {
                double t = (double)vectores[(size_t)i * d + k] - mu[k];
                n2 += t * t;
            }
            normas2[i] = (float)n2;
            suma_n2 += n2;
        }
        
        double sigma = sqrt(suma_n2 / N);

        if (sigma <= 0)
        {
            sigma = 1;
        }

        radio_esfera = (float)(p.rho * sigma);

        centros_esf.assign(nodos.size() * de, 0.0f);
        radios_esf.assign(nodos.size(), 0.0f);
        vector<float> img(de);

        for (size_t j = 0; j < nodos.size(); j++)
        {
            const Nodo& nodo = nodos[j];
            fill(suma.begin(), suma.end(), 0.0);
            for (int pos = nodo.inicio; pos < nodo.inicio + nodo.cantidad; pos++)
            {
                imagen(&vectores[(size_t)pos * d], img.data());
                for (int k = 0; k < de; k++)
                {
                    suma[k] += img[k];
                }
            }

            double norma = 0;
            for (int k = 0; k < de; k++)
            {
                suma[k] /= nodo.cantidad;
                norma += suma[k] * suma[k];
            }

            norma = sqrt(norma);
            float* c = &centros_esf[j * de];
            if(norma > 0)
            {
                for (int k = 0; k < de; k++)
                {
                    c[k] = (float)(radio_esfera * suma[k] / norma);
                }
            }
            else
            {
                c[d] = radio_esfera;
            }
            float radio = 0;
            for (int pos = nodo.inicio; pos < nodo.inicio + nodo.cantidad; pos++)
            {
                imagen(&vectores[(size_t)pos * d], img.data());
                radio = max(radio, distancia_real(img.data(), c, de));
            }
            radios_esf[j] = radio;
        }
    }

    //ball tree
    void build(const float* datos, int N_, int d_, const Params& params)
    {
        N = N_;
        d = d_;
        p = params;
        nodos.clear();
        centros.clear();
        radios.clear();
        vectores.clear();
        vectores_u8.clear();
        p.hojas_uint8 = false;
        mu.clear();
        normas2.clear();
        centros_esf.clear();
        radios_esf.clear();
        radio_esfera = 0;
        ids.resize(N);
        for (int i = 0; i < N; i++)
        {
            ids[i] = i;
        }
        if (N == 0)
        {
            return;
        }

        Nodo raiz;
        raiz.cantidad = N;
        nodos.push_back(raiz);
        centros.resize(d);
        radios.resize(1);

        vector<double> suma(d);
        vector<float> centros_kmeans;
        vector<float> imagenes;
        float radio_kmeans = 0;
        if (p.rho > 0 && p.kmeans_esferico)
        {
            radio_kmeans = imagenes_esfera(datos, imagenes);
        }
        int dk =d;

        if (radio_kmeans > 0)
        {
            dk = d + 1;
        }

        for (size_t i = 0; i < nodos.size(); i++)
        {
            Nodo nodo = nodos[i];
            const int* tramo = ids.data() + nodo.inicio;

            fill(suma.begin(), suma.end(), 0.0);
            for (int t = 0; t < nodo.cantidad; t++)
            {
                const float* v = datos + (size_t)tramo[t] * d;
                for (int k = 0; k < d; k++)
                {
                    suma[k] += v[k];
                }
            }
            float* centro = &centros[i * d];
            for (int k = 0; k < d; k++)
            {
                centro[k] = (float)(suma[k] / nodo.cantidad);
            }

            float radio = 0;
            for (int t = 0; t < nodo.cantidad; t++)
            {
                radio = max(radio, distancia_real(datos + (size_t)tramo[t] * d, centro, d));
            }
            radios[i] = radio;

            // idea: granular balls
            if (nodo.cantidad <= p.m || (p.eps > 0 && radio <= p.eps))
            {
                continue;
            }

            vector<int> grupo(tramo, tramo + nodo.cantidad);
            vector<int> asignacion;
            if (radio_kmeans > 0)
            {
                asignacion = kmeans(imagenes.data(), dk, grupo, p.b, p.iter_kmeans, p.semilla + i, centros_kmeans, radio_kmeans);
            }
            else
            {
                asignacion = kmeans(datos, d, grupo, p.b, p.iter_kmeans, p.semilla + i, centros_kmeans);
            }

            int b_real = (int)centros_kmeans.size() / dk;

            vector<int> cuenta(b_real, 0);
            for (int a : asignacion)
            {
                cuenta[a]++;
            }
            int no_vacios = 0;

            for (int c : cuenta)
            {
                if (c > 0)
                {
                    no_vacios++;
                }

            }

            if (no_vacios < 2)
            {
                continue;
            }

            vector<int> desde(b_real, 0);
            for (int j = 1; j < b_real; j++)
            {
                desde[j] = desde[j - 1] + cuenta[j - 1];
            }

            vector<int> posicion = desde;

            for (int t = 0; t < nodo.cantidad; t++)
            {
                ids[nodo.inicio + posicion[asignacion[t]]++] = grupo[t];
            }

            nodos[i].primer_hijo = (int)nodos.size();
            nodos[i].n_hijos = no_vacios;
            for (int j = 0; j < b_real; j++)
            {
                if (cuenta[j] == 0)
                {
                    continue;
                }
                Nodo hijo;
                hijo.inicio = nodo.inicio + desde[j];
                hijo.cantidad = cuenta[j];
                nodos.push_back(hijo);
            }
            centros.resize(nodos.size() * d);
            radios.resize(nodos.size());
        }

        vectores.resize((size_t)N * d);
        for(int i = 0; i < N; i++)
        {
            copy(datos + (size_t)ids[i] * d, datos + (size_t)(ids[i] + 1) * d, vectores.begin() + (size_t)i * d);
        }
        if (p.rho > 0)
        {
            proyectar();
        }
    }

    //ball tree
    vector<int> search(const float* q, int k, int nprobe, Estadisticas& est, vector<float>* distancias = nullptr) const
    {
        est = Estadisticas();
        if (distancias)
        {
            distancias->clear();
        }

        k = min(k, N);
        if (k <= 0 || nodos.empty())
        {
            return {};
        }

        vector<uint8_t> q_u8(d);
        bool usar_u8 = p.hojas_uint8 && vectores_u8.size() == (size_t)N * d && a_uint8_exacto(q, d, q_u8.data());

        bool esf = p.rho > 0 && !centros_esf.empty();
        int de = d + 1;
        vector<float> q_esf(esf ? de : 0);

        double q_n2 = esf ? imagen(q, q_esf.data()) : 0;

        double r2 = (double)radio_esfera * radio_esfera;

        priority_queue<pair<float, int>> mejores;
        priority_queue<float> esfericos;
        using Pendiente = tuple<float, float, int>;
        priority_queue<Pendiente, vector<Pendiente>, greater<Pendiente>> cola;

        auto podar = [&](float lb)
        {
            if (esf)
            {
                return (int)esfericos.size() == k && lb * lb > esfericos.top();
            }
            return (int)mejores.size() == k && lb * lb > mejores.top().first;
        };

        auto agregar = [&](int j)
        {
            float dist, lb;
            if (esf)
            {
                dist = distancia_real(q_esf.data(), &centros_esf[(size_t)j * de], de);
                lb = max(0.0f, dist - radios_esf[j]);
            }
            else
            {
                dist = distancia_real(q, &centros[(size_t)j * d], d);
                lb = max(0.0f, dist - radios[j]);
            }

            float clave = dist;
            if (p.orden_lb)
            {
                clave = lb;
            }
            
            if (!podar(lb))
            {
                cola.push({clave, lb, j});
            }
        };

        agregar(0);
        while (!cola.empty())
        {
            auto [clave, lb, j] = cola.top();
            cola.pop();
            if (podar(lb))
            {
                continue;
            }
            const Nodo& nodo = nodos[j];
            
            if (nodo.n_hijos > 0)
            {
                for (int h = nodo.primer_hijo; h < nodo.primer_hijo + nodo.n_hijos; h++)
                {
                    agregar(h);
                }
                continue;
            }

            if (est.hojas_visitadas >= nprobe)
            {
                break;
            }

            for (int pos = nodo.inicio; pos < nodo.inicio + nodo.cantidad; pos++)
            {
                float dist2;
                if (usar_u8) dist2 = distancia2_u8(q_u8.data(), &vectores_u8[(size_t)pos * d], d);
                
                else  dist2 =distancia2(q, &vectores[(size_t)pos * d], d);

                if ((int)mejores.size() < k)
                {
                    mejores.push({dist2, pos});
                }

                else if (dist2 < mejores.top().first)
                {
                    mejores.pop();
                    mejores.push({dist2, pos});
                }

                if (esf)
                {
                    float cuerda2 = (float)(4.0 * r2 *r2 * dist2 / ((q_n2 + r2) * ((double)normas2[pos] + r2)));
                    if ((int)esfericos.size() < k)
                    {
                        esfericos.push(cuerda2);
                    }
                    else if (cuerda2 <esfericos.top())
                    {
                        esfericos.pop();
                        esfericos.push(cuerda2);
                    }
                }
            }
            est.hojas_visitadas++;
        }

        vector<int> resultado(mejores.size() );
        if (distancias)
        {
            distancias->resize(mejores.size());
        }

        for (int i = (int)resultado.size() - 1; i >= 0; i--)
        {
            if (distancias)
            {
                (*distancias)[i] = mejores.top().first;
            }
            resultado[i] = ids[mejores.top().second];
            mejores.pop();
        }

        return resultado;
    }
};
