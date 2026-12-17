"""Convert the pinned torchcrepe Tiny archive into native time-major kernels."""
import hashlib
import io
import pickle
import sys
import zipfile
from collections import OrderedDict
from pathlib import Path
import numpy as np

source = Path(sys.argv[1]).read_bytes()
if hashlib.sha256(source).hexdigest() != 'd4993eea36ed1a0ad9ac549c740dae5265b049ce72004f00c2f59e01c0be8432':
    raise ValueError('Unexpected torchcrepe Tiny archive')
archive = zipfile.ZipFile(io.BytesIO(source))

def tensor(storage, offset, size, stride, *_):
    return np.lib.stride_tricks.as_strided(storage[offset:], size,
                                          tuple(s * storage.itemsize for s in stride))

class Weights(pickle.Unpickler):
    def find_class(self, module, name):
        return {('collections', 'OrderedDict'): OrderedDict,
                ('torch._utils', '_rebuild_tensor_v2'): tensor,
                ('torch', 'FloatStorage'): '<f4', ('torch', 'LongStorage'): '<i8'}[module, name]

    def persistent_load(self, item):
        return np.frombuffer(archive.read('archive/data/' + item[2]), dtype=item[1])

w = Weights(io.BytesIO(archive.read('archive/data.pkl'))).load()
with Path(__file__).with_name('tiny.bin').open('wb') as out:
    for i in range(1, 7):
        prefix = 'conv' + str(i)
        bn = prefix + '_BN.'
        scale = w[bn+'weight'] / np.sqrt(w[bn+'running_var'] + 0.001)
        for row in (w[prefix+'.weight'].transpose(2,1,0,3), w[prefix+'.bias'],
                    scale, w[bn+'bias'] - scale*w[bn+'running_mean']):
            out.write(row.astype('<f4').tobytes())
    for key in ('classifier.weight', 'classifier.bias'):
        out.write(w[key].astype('<f4').tobytes())
