#!/bin/bash
cd "$(dirname "$0")/.." || exit 1

case "$1" in
    sift)
        datos=data/out; dataset=sift1m; n=0; metodos="hnsw hnsw_u8 sbtree"; m=512; b=32 ;;
    rapido)
        datos=data/out; dataset=sift100k; n=100000; metodos="hnsw hnsw_u8 sbtree"; m=512; b=32 ;;
    glove)
        datos=data/glove-25-angular; dataset=glove25; n=0; metodos="hnsw sbtree"; m=128; b=32 ;;
    *)
        echo "uso: ./tools/correr.sh sift|glove|rapido"
        exit 1 ;;
esac

if [ ! -f "$datos/train.bin" ]; then
    echo "falta $datos/train.bin"
    exit 1
fi

opciones="-O3 -march=native -std=c++17 -Wall -Wextra"
usearch="-DUSEARCH_USE_NUMKONG=1 -DNK_DYNAMIC_DISPATCH=1 -Iinclude -Ithird_party/usearch/include -Ithird_party/usearch/numkong/include"
mkdir -p build/numkong
for fuente in third_party/usearch/numkong/c/*.c; do
    objeto=build/numkong/$(basename "$fuente" .c).o
    if [ ! "$objeto" -nt "$fuente" ]; then
        gcc -O3 -std=c11 -c -DNK_DYNAMIC_DISPATCH=1 -DNK_TARGET_HASWELL=1 -Ithird_party/usearch/numkong/include "$fuente" -o "$objeto" || exit 1
    fi
done

g++ $opciones $usearch bench/benchmark.cpp build/numkong/*.o -pthread -o build/benchmark_hnsw || exit 1
g++ $opciones -DUSEARCH_SBTREE $usearch bench/benchmark.cpp build/numkong/*.o -pthread -o build/benchmark_sbtree || exit 1

fijar=""
if command -v taskset > /dev/null; then
    fijar="taskset -c 2"
fi

salida=build/salida/$dataset
rm -rf "$salida"
mkdir -p "$salida"
for metodo in $metodos; do
    if [ "$metodo" = sbtree ]; then
        SBTREE_M=$m SBTREE_B=$b $fijar ./build/benchmark_sbtree "$datos" "$dataset" sbtree "$salida" "$n" "$NPROBE" || exit 1
    else
        $fijar ./build/benchmark_hnsw "$datos" "$dataset" "$metodo" "$salida" "$n" "$EF" || exit 1
    fi
done
