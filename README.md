# sb-tree

arbol de esferas (sb-tree) integrado en usearch, comparado con hnsw

## archivos

- include/sbtree.hpp: el arbol
- third_party/usearch/include/usearch/index_dense.hpp: usearch con mis cambios dentro de `#ifdef USEARCH_SBTREE`
- bench/benchmark.cpp: mide recall@50, tiempo de indexado y tiempo promedio de consulta
- tools/convert_hdf5.py: pasa el hdf5 a .bin
- tools/correr.sh: compila y corre.
- results/: tablas finales (sift, glove, ablacion) y todos los pasos del barrido (barrido_*.csv)

## datos

descargar de ann-benchmarks:

- http://ann-benchmarks.com/sift-128-euclidean.hdf5
- http://ann-benchmarks.com/glove-25-angular.hdf5

convertir:

    python3 tools/convert_hdf5.py sift-128-euclidean.hdf5 data/out
    python3 tools/convert_hdf5.py glove-25-angular.hdf5 data/glove-25-angular normalizar

## ejecutar

    ./tools/correr.sh rapido
    ./tools/correr.sh sift
    ./tools/correr.sh glove

rapido usa 100 mil puntos de sift. para fijar el parametroo:

    NPROBE=50 EF=50 ./tools/correr.sh rapido

## codigo propio y codigo de usearch

archivos que agregue:

- include/sbtree.hpp
- bench/benchmark.cpp
- tools/convert_hdf5.py
- tools/correr.sh
- results/ (resultados de los experimentos)

archivo de usearch que modifique:

- third_party/usearch/include/usearch/index_dense.hpp, solo lo que esta dentro de `#ifdef USEARCH_SBTREE` (buscar USEARCH_SBTREE). esta en el include (18-20), datos_sbtree_t, resultado_sbtree_t, construir_sbtree_, agregar_sbtree_ y buscar_sbtree_ (528-612), constructor de movimiento (692-694), swap (723-725), size (809-815), memory_usage (940-950), add (996-1003), search (1018-1025), reserve (1240-1250) y remove (1796-1830)

todo lo demas dentro de third_party/usearch es usearch 2.26.5 sin cambios

## ejecutar hnsw o sbtree por separado

correr.sh compila el mismo benchmark dos veces, sin la opcion USEARCH_SBTREE (hnsw original de usearch) y con ella (sbtree), despues de compilar una vez con ./tools/correr.sh rapido se puede correr cada uno solo:

    mkdir -p build/salida/prueba
    ./build/benchmark_hnsw data/out sift100k hnsw build/salida/prueba 100000
    ./build/benchmark_hnsw data/out sift100k hnsw_u8 build/salida/prueba 100000
    SBTREE_M=512 SBTREE_B=32 ./build/benchmark_sbtree data/out sift100k sbtree build/salida/prueba 100000

argumentos, en orden:

1. carpeta con train.bin (data/out para sift, data/glove-25-angular para glove)
2. nombre del conjunto, se usa para nombrar los archivos de salida (sift100k, sift1m, glove25)
3. metodo: hnsw, hnsw_u8 o sbtree
4. carpeta donde se guardan los resultados
5. cantidad de puntos a usar (0 = todos)
6. opcional: ef o nprobe fijo, si no se pone se hace el barrido hasta recall 0.95