import sys, os, h5py, numpy as np

src, out = sys.argv[1], sys.argv[2]
os.makefirs (out, exist_ok = True)
f = h5py.File(src, "r")

print ("camposs: ", list(f.keys()))

def save (name, dtype):
    a = np.asarray(f[name], dtype = dtype)
    with open(f"{out}/{name}.bin", "wb") as g:
        np.array(a.shape, dtype = np.int32).tofile(g)
        a.tofile(g)
    print(name, a.shape)

save("train", np.float32)
save("test", np.float32)
save("neighbors", np.int32)