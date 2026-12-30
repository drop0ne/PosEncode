"""Shared CPU fixtures, gradient checks and full-capacity stress tests."""
import math
from pathlib import Path
import random
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "python"))
import posencode as pe


def require(ok, message):
    if not ok:
        raise AssertionError(message)


def reject(func, *args):
    try:
        func(*args)
    except (TypeError, ValueError, OverflowError):
        return
    raise AssertionError("expected bad input to fail")


def validation():
    for args in ((0, 1), (1, 0), (1, 65537), (257, 256), (2**64, 2), (True, 1),
                 (1, 2.0), (2, 2, pe.MAX_POSITION), (2, 1, -1), (1, 1, False)):
        reject(pe.encode, *args)
    for x in ([], [[]], [[1], [1, 2]], [[math.inf]], [[math.nan]], [[True]],
              [["7"]], [[10**1000]], [[1]*257]*256):
        reject(pe.add, x)
        reject(pe.backward, x)
    reject(pe.add, [[1], [2]], pe.MAX_POSITION)
    require(pe.encode(1, 5) == ((0, 1, 0, 1, 0),), "origin")
    require(pe.encode(5, 7, 13) == pe.encode(2, 7, 13) + pe.encode(3, 7, 15), "chunk offsets")


def cases():
    rng = random.Random(2718)
    yield 1, 1, pe.MAX_POSITION
    yield 2, 3, 0
    yield 3, 4, 1
    for _ in range(64):
        yield rng.randint(1, 7), rng.randint(1, 17), rng.randrange(4096)
    for d in (1, 2, 8, 32, 256, 512, 4096, 65536):
        n = pe.MAX_ELEMENTS // d
        yield n, d, pe.MAX_POSITION - (n-1)


def fixture(n, d, start):
    count = n*d
    x = [[((i*d+j) % 17-8)/8 for j in range(d)] for i in range(n)]
    dy = [[((i*d+j) % 11-5)/4 for j in range(d)] for i in range(n)]
    table = pe.encode(n, d, start)
    y = pe.add(x, start)
    dx = pe.backward(dy)
    result = []

    def objective():
        z = pe.add(x, start)
        return math.fsum(a*b for row, grad in zip(z, dy) for a, b in zip(row, grad))

    for k in range(count):
        i, j = divmod(k, d)
        v, t = x[i][j], table[i][j]
        require(abs(t) <= 1 and y[i][j] == v+t and dx[i][j] == dy[i][j], (n,d,k))
        if count <= 128 or k % 1013 == 0 or k+1 == count:
            # Independent inverse-wavelength formula, including odd widths.
            theta = (start+i) / 10000**(2*(j//2)/d)
            expected = (math.cos if j % 2 else math.sin)(theta)
            require(abs(t-expected) < 2e-12 + 1e-15*abs(theta), (start,i,j,t,expected))
            result.extend((t, y[i][j], dx[i][j]))
        if count <= 128:
            h = 1e-5
            x[i][j] = v+h
            plus = objective()
            x[i][j] = v-h
            minus = objective()
            x[i][j] = v
            require(abs((plus-minus)/(2*h) - dx[i][j]) < 1e-8, "gradient")
    return result


def main(c, cpp):
    validation()
    batch = list(cases())
    request = "".join(f"{n} {d} {p}\n" for n, d, p in batch)
    expected = [v for case in batch for v in fixture(*case)]
    for exe in (c, cpp):
        output = subprocess.check_output([exe], input=request, text=True, timeout=90)
        actual = list(map(float, output.split()))
        require(len(actual) == len(expected), "missing values")
        for i, (a, b) in enumerate(zip(actual, expected)):
            require(abs(a-b) < 1e-12, (exe, i, a, b))
    small = sum(n*d for n, d, _ in batch if n*d <= 128)
    total = sum(n*d for n, d, _ in batch)
    print(f"PASS PosEncode: {len(batch)} cases, {total} elements, {small} gradients per language,"
          f" {len(expected)} values compared per native executable, {c} and {cpp}")


if __name__ == "__main__":
    main(*sys.argv[1:])
