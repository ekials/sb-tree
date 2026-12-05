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

## correr

    ./tools/correr.sh rapido
    ./tools/correr.sh sift
    ./tools/correr.sh glove

rapido usa 100 mil puntos de sift. para fijar el parametroo:

    NPROBE=50 EF=50 ./tools/correr.sh rapido