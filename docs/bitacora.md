# Bitacora SB-Tree

## 2026-10-22 (jueves)
Que hice:
- Cree la carpeta del proyecto sb-tree con git (rama main) y la estructura de carpetas (para estar mas organizada)
- Cree el entorno virtual de python e instale usearch 2.26.5, h5py 
- Guarde la informacion del equipo en docs/entorno.txt (para el informe uu (creo que es necesaro))


## 2026-10-22 / 23
Que hice:
- Descargue SIFT (501 MB) y lo convertí a train.bin, test.bin y neighbors.bin con convert_hdf5.p
- Compile y corri brute_force: con N = 1 millón y 100 consultas, recall@10 = 1 contra neighbors.bin
- medi el tiempo de la fuerza bruta: 82.7 ms por consulta (un solo hilo)

Que aprendi¿
- Un recall de 1 comprueba que el lector de datos y el calculo de distancias estaqn bien
- La fuerza bruta crece lineal con N, por eso se necesitan indices

Que sigue
- Medir el baseline de HNSW con USearch (recall, latencia y memoria) con 100 mil vectores

## 2026-10-25 / 26
Que hice:
- Implemente un poco de sbtree.h
