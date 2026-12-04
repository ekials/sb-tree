#pragma once
#ifdef USEARCH_SBTREE
#define index_dense_t index_dense_hnsw_t
#endif
#include_next <usearch/index_dense.hpp>
#ifdef USEARCH_SBTREE
#undef index_dense_t
#include "sbtree.hpp"
#include <climits>
#include <cstdlib>
using namespace std;

namespace unum
{
    namespace usearch
    {

        inline int entero_de_entorno(const char* nombre, int defecto)
        {
            const char* texto = getenv(nombre);
            if (!texto || !*texto)
            {
                return defecto;
            }
            int valor = atoi(texto);
            return valor > 0 ? valor : defecto;
        }

        inline float real_de_entorno(const char* nombre)
        {
            const char* texto = getenv(nombre);
            if (!texto)
            {
                return 0;
            }
            return (float)atof(texto);
        }

        struct error_sbtree_t
        {
            const char* mensaje = nullptr;

            const char* release()
            {
                const char* m = mensaje;
                mensaje = nullptr;
                return m;
            }
        };

        struct paso_sbtree_t
        {
            error_sbtree_t error;

            explicit operator bool() const
            {
                return error.mensaje == nullptr;
            }
        };

        struct borrado_sbtree_t
        {
            error_sbtree_t error;
            size_t completed = 0;

            explicit operator bool() const
            {
                return error.mensaje == nullptr;
            }
        };

        struct metrica_sbtree_t
        {
            const char* isa_name() const
            {
                return "sbtree_escalar";
            }
        };

        struct resultado_sbtree_t
        {
            struct miembro_t
            {
                default_key_t key;
            };

            struct coincidencia_t
            {
                miembro_t member;
                float distance;
            };

            vector<default_key_t> claves;
            vector<float> distancias;
            size_t computed_distances = 0;
            size_t visited_members = 0;
            error_sbtree_t error;

            explicit operator bool() const
            {
                return error.mensaje == nullptr;
            }

            bool empty() const
            {
                return claves.empty();
            }

            size_t size() const
            {
                return claves.size();
            }

            coincidencia_t operator[](size_t i) const
            {
                return coincidencia_t{miembro_t{claves[i]}, distancias[i]};
            }

            size_t dump_to(default_key_t* salida_claves) const
            {
                copy(claves.begin(), claves.end(), salida_claves);
                return claves.size();
            }

            size_t dump_to(default_key_t* salida_claves, float* salida_distancias) const
            {
                copy(distancias.begin(), distancias.end(), salida_distancias);
                return dump_to(salida_claves);
            }
        };

        struct estado_sbtree_t;

        //mio
        class index_dense_t
        {
        public:
            using vector_key_t = default_key_t;

            static estado_sbtree_t make(metric_punned_t metrica, index_dense_config_t configuracion = {});
            static estado_sbtree_t make(const char* ruta);

            void reserve(index_limits_t limites)
            {
                esperados = limites.members;
                if (!construido)
                {
                    datos.reserve(esperados * d);
                    claves.reserve(esperados);
                }
            }

            paso_sbtree_t add(vector_key_t clave, const float* vector, size_t = 0)
            {
                paso_sbtree_t paso;
                if (construido)
                {
                    paso.error.mensaje = "sbtree no admite agregar despues de construir";
                    return paso;
                }
                datos.insert(datos.end(), vector, vector + d);
                claves.push_back(clave);
                if (claves.size() == esperados)
                {
                    construir();
                }
                return paso;
            }

            void construir()
            {
                if (construido || claves.empty())
                {
                    return;
                }
                Params p;
                p.m = entero_de_entorno("SBTREE_M", 512);
                p.b = entero_de_entorno("SBTREE_B", 32);
                p.iter_kmeans = entero_de_entorno("SBTREE_ITER", 25);
                p.rho = real_de_entorno("SBTREE_RHO");
                p.eps = real_de_entorno("SBTREE_EPS");
                p.semilla = 42;
                arbol.build(datos.data(), (int)claves.size(), (int)d, p);
                arbol.cuantizar_uint8();
                vector<float>().swap(datos);
                construido = true;
            }

            resultado_sbtree_t search(const float* consulta, size_t k, size_t = 0)
            {
                resultado_sbtree_t resultado;
                construir();
                Estadisticas est;
                vector<int> ids = arbol.search(consulta, (int)k, nprobe, est, &resultado.distancias);
                resultado.claves.resize(ids.size());
                for (size_t i = 0; i < ids.size(); i++)
                {
                    resultado.claves[i] = claves[ids[i]];
                }
                resultado.computed_distances = (size_t)(est.dist_centros + est.dist_vectores);
                resultado.visited_members = (size_t)est.dist_vectores;
                return resultado;
            }

            borrado_sbtree_t remove(vector_key_t)
            {
                borrado_sbtree_t borrado;
                borrado.error.mensaje = "sbtree no admite borrar";
                return borrado;
            }

            paso_sbtree_t save(const char*) const
            {
                paso_sbtree_t paso;
                paso.error.mensaje = "sbtree no se puede guardar en archivo";
                return paso;
            }

            void change_expansion_search(size_t n)
            {
                nprobe = n > (size_t)INT_MAX ? INT_MAX : (int)n;
            }

            size_t expansion_search() const
            {
                return (size_t)nprobe;
            }

            size_t connectivity() const
            {
                return configuracion.connectivity;
            }

            size_t size() const
            {
                return construido ? (size_t)arbol.N : claves.size();
            }

            size_t dimensions() const
            {
                return d;
            }

            metrica_sbtree_t metric() const
            {
                return metrica_sbtree_t();
            }

            size_t memory_usage() const
            {
                return datos.capacity() * sizeof(float) + claves.capacity() * sizeof(vector_key_t) + arbol.vectores.capacity() * sizeof(float) + arbol.vectores_u8.capacity() + arbol.ids.capacity() * sizeof(int) + arbol.nodos.capacity() * sizeof(Nodo) + arbol.centros.capacity() * sizeof(float) + arbol.radios.capacity() * sizeof(float) + (arbol.mu.capacity() + arbol.normas2.capacity() + arbol.centros_esf.capacity() + arbol.radios_esf.capacity()) * sizeof(float);
            }

            SBTree arbol;

        private:
            size_t d = 0;
            size_t esperados = 0;
            int nprobe = 64;
            bool construido = false;
            index_dense_config_t configuracion;
            vector<float> datos;
            vector<vector_key_t> claves;
        };

        struct estado_sbtree_t
        {
            index_dense_t index;
            error_sbtree_t error;

            explicit operator bool() const
            {
                return error.mensaje == nullptr;
            }
        };

        inline estado_sbtree_t index_dense_t::make(metric_punned_t metrica, index_dense_config_t configuracion)
        {
            estado_sbtree_t estado;
            if (metrica.metric_kind() != metric_kind_t::l2sq_k || metrica.scalar_kind() != scalar_kind_t::f32_k)
            {
                estado.error.mensaje = "sbtree solo acepta l2sq y f32";
                return estado;
            }
            estado.index.d = metrica.dimensions();
            estado.index.configuracion = configuracion;
            if (configuracion.expansion_search > 0)
            {
                estado.index.change_expansion_search(configuracion.expansion_search);
            }
            return estado;
        }

        inline estado_sbtree_t index_dense_t::make(const char*)
        {
            estado_sbtree_t estado;
            estado.error.mensaje = "sbtree no se carga de archivo, usa add";
            return estado;
        }

    }
}
#endif
