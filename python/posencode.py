"""Fixed sinusoidal positions for a single sequence of feature rows."""
import math

MAX_ELEMENTS = 65536
MAX_POSITION = 2147483647


def _shape(rows, width):
    if (type(rows) is not int or type(width) is not int or rows < 1
            or width < 1 or rows > MAX_ELEMENTS // width):
        raise ValueError("invalid matrix dimensions")


def _number(value):
    if type(value) not in (int, float):
        raise TypeError("expected an int or float")
    value = float(value)
    if not math.isfinite(value):
        raise ValueError("nonfinite input")
    return value


def _matrix(x):
    n = len(x)
    width = len(x[0]) if n else 0
    _shape(n, width)
    result = []
    for i in range(n):
        row = x[i]
        if len(row) != width:
            raise ValueError("inconsistent row widths")
        result.append(tuple(_number(row[j]) for j in range(width)))
    return tuple(result)


def encode(rows, width, start=0):
    """Return the position table for start through start + rows - 1."""
    _shape(rows, width)
    if type(start) is not int or not 0 <= start <= MAX_POSITION - (rows - 1):
        raise ValueError("invalid position range")
    rates = [math.pow(10000.0, -j / width) for j in range(0, width, 2)]

    def features(position):
        for k, rate in enumerate(rates):
            angle = position * rate
            yield math.sin(angle)
            if 2*k + 1 < width:
                yield math.cos(angle)

    return tuple(tuple(features(p)) for p in range(start, start + rows))


def add(x, start=0):
    """Return x plus the fixed table with matching shape."""
    x = _matrix(x)
    table = encode(len(x), len(x[0]), start)
    return tuple(tuple(v + t for v, t in zip(row, offsets))
                 for row, offsets in zip(x, table))


def backward(dy):
    """Pass the upstream gradient through the additive operation."""
    return _matrix(dy)
