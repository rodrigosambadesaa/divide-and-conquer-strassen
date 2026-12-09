# Strassen con enteros arbitrariamente grandes en C

Implementación en C del algoritmo de multiplicación de matrices de Strassen, basada en el gist original [`strassen.c`](https://gist.github.com/rodrigosambadesaa/b15e403779cf11f77b40bc03bae2a4ca).

Los elementos de las matrices son `mpz_t` de [GMP](https://gmplib.org/), por lo que no tienen un límite fijo de dígitos: el límite práctico es la memoria disponible. La única ruta de multiplicación utilizada es Strassen; únicamente las matrices de tamaño `1×1` y `2×2` usan el caso base directo previsto por el algoritmo.

## Ejecutar sin Docker

Dependencias Debian/Ubuntu:

```bash
sudo apt-get install build-essential cmake libgmp-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Benchmark incremental:

```bash
./build/strassen-benchmark --max-size 1024 --digits 32
```

`--digits` controla el tamaño aproximado de los enteros iniciales. El programa imprime CSV con el tiempo de cada tamaño `2, 4, 8, ..., 1024`.

## Ejecutar con Docker

```bash
docker build -t strassen-bigint .
docker run --rm strassen-bigint
```

O ejecutar el conjunto de pruebas dentro del contenedor:

```bash
docker run --rm strassen-bigint ctest --test-dir /app/build --output-on-failure
```

Para modificar el benchmark sin reconstruir la imagen:

```bash
docker run --rm strassen-bigint /app/build/strassen-benchmark --max-size 1024 --digits 64
```

## GitHub Actions

El workflow instala GMP y CMake, compila en modo Release, ejecuta las pruebas de corrección y ejecuta el benchmark completo hasta `1024×1024`. Los resultados del benchmark quedan guardados como artefacto CSV.

## Comparacion de algoritmos

El proyecto incluye cuatro variantes exactas: convencional, convencional por bloques, Winograd y Strassen. La comparacion reproducible se ejecuta con:

```bash
./build/algorithm-comparison --max-size 256 --digits 32 > comparison.csv
python3 scripts/generate_report.py comparison.csv
```

El script genera una grafica SVG y el informe `output/pdf/informe-evaluacion-algoritmos.pdf`. Los algoritmos con exponentes teoricos inferiores a Strassen no se incluyen como implementaciones practicas porque sus constantes y complejidad hacen que no sean competitivos en estos tamanos.
