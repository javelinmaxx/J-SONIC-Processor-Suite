# CREPE Tiny weights

ANG embeds the [CREPE](https://github.com/marl/crepe) Tiny weights from [torchcrepe at 19e2ec3](https://github.com/maxrmorrison/torchcrepe/tree/19e2ec3d494c0797a5ff2a11408ec5838fba6681/torchcrepe/assets). Both [CREPE](CREPE-LICENSE.txt) and [torchcrepe](torchcrepe-LICENSE.txt) are MIT-licensed. Both notices are included in the binary data.

The checked-in file contains little-endian float32 convolution kernels in time/input/output order, biases, batch normalization coefficients and classifier weights. ANG uses its own streaming C++ inference code. Only regenerating the data requires Python and NumPy. Run from this directory.

```sh
curl -fL https://raw.githubusercontent.com/maxrmorrison/torchcrepe/19e2ec3d494c0797a5ff2a11408ec5838fba6681/torchcrepe/assets/tiny.pth -o /tmp/ang-tiny.pth
python3 pack.py /tmp/ang-tiny.pth
```

The converter checks the source SHA-256 digest before unpacking.
