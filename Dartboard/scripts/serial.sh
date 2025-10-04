#!/bin/bash

# Nombre del programa
PROG="dartboard_serial"
SRC="../dartboard_serial.c"


# Crear carpeta de resultados
mkdir -p ../csv

# Compilar normal y con O3
gcc -o $PROG $SRC -lm
gcc -O3 -o ${PROG}O3 $SRC -lm

# Archivo CSV de salida
CSV_NORM="../csv/${PROG}.csv"
CSV_O3="../csv/${PROG}O3.csv"

# Encabezados
echo "Iteraciones,Tiempo(s)" > $CSV_NORM
echo "Iteraciones,Tiempo(s)" > $CSV_O3

# Rango de pruebas (puedes ajustar)
for n in 10000 50000 100000 500000 1000000; do
    echo "Ejecutando con $n iteraciones..."

    # Normal (3 repeticiones y promedio)
    total=0
    for i in {1..3}; do
        t=$(./$PROG $n)
        total=$(echo "$total + $t" | bc -l)
    done
    avg=$(echo "$total / 3" | bc -l)
    echo "$n,$avg" >> $CSV_NORM

    # Optimizado
    total=0
    for i in {1..3}; do
        t=$(./${PROG}O3 $n)
        total=$(echo "$total + $t" | bc -l)
    done
    avg=$(echo "$total / 3" | bc -l)
    echo "$n,$avg" >> $CSV_O3
done

echo "✅ Pruebas completadas. Resultados en ../csv/"
