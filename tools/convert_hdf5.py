import sys, os, h5py, numpy as np

rigen = sys.argv[1]
destino = sys.argv[2]
normalizar = len(sys.argv) > 3 and sys.argv[3] == "normalizar"

os.makedirs (destino, exist_ok = True)
archivo = h5py.File(origen, "r")
a = np.asarray(archivo["train"], dtype=np.float32)
archivo.close()

if normalizar:
    normas = np.linalg.norm(a.astype(np.float64), axis=1)
    normas[normas == 0] = 1.0
    a = (a / normas[:, None]).astype(np.float32)
    
with open(f"{destino}/train.bin", "wb") as g:
    np.array(a.shape, dtype=np.int32).tofile(g)
    a.tofile(g)
print("train", a.shape)
