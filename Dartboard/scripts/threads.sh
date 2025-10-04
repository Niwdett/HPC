#!/usr/bin/env bash
set -u

# Archivo: run_parallel.sh
# Uso: ./run_parallel.sh
# Requisitos: dartboard_parallel.c en el mismo directorio

# Parámetros de prueba
PRECISIONS=(10000 1000000 100000000 10000000000)
THREADS=(4 6 8 10 12 14)
REPS=10

CSV_DIR="../csv"
CSV_NORMAL="$CSV_DIR/parallel.csv"
CSV_O3="$CSV_DIR/parallelO3.csv"
SRC="dartboard_parallel.c"
BIN_NORMAL="./dartboard_parallel"
BIN_O3="./dartboard_parallelO3"

# Crea directorio ../csv si no existe
mkdir -p "$CSV_DIR" || { echo "No se pudo crear $CSV_DIR"; exit 1; }

# Compilar versiones
echo "Compilando $SRC (versión normal)..."
if ! gcc -std=c11 -pthread "$SRC" -o "$BIN_NORMAL"; then
  echo "Error al compilar la versión normal."; exit 1
fi

echo "Compilando $SRC (versión optimizada -O3)..."
if ! gcc -std=c11 -pthread -O3 "$SRC" -o "$BIN_O3"; then
  echo "Error al compilar la versión optimizada."; exit 1
fi

# Función que ejecuta las pruebas para un binario y guarda en un CSV
# run_tests_parallel <program> <csv_file>
run_tests_parallel() {
  local program="$1"
  local csv_file="$2"

  # Cabecera del CSV
  echo "repetition,threads,precision,output" > "$csv_file"

  for thr in "${THREADS[@]}"; do
    for prec in "${PRECISIONS[@]}"; do
      for ((rep=1; rep<=REPS; rep++)); do
        echo "Ejecutando: programa='$program' threads=$thr precision=$prec repetition=$rep"
        
        # Ejecutar y capturar salida (limpiando coma final)
        output=$("$program" "$prec" "$thr" 2>/dev/null | tr -d ' \t\r\n,') || true

        # Si falla, registrar "ERROR"
        if [ -z "$output" ]; then
          output="ERROR"
        fi

        # Guardar en CSV
        echo "${rep},${thr},${prec},${output}" >> "$csv_file"
      done
    done
  done
}

# Ejecutar tests para ambas versiones
echo "Iniciando pruebas para versión normal..."
run_tests_parallel "$BIN_NORMAL" "$CSV_NORMAL"
echo "Pruebas versión normal completadas. Resultados en: $CSV_NORMAL"

echo "Iniciando pruebas para versión optimizada (-O3)..."
run_tests_parallel "$BIN_O3" "$CSV_O3"
echo "Pruebas versión optimizada completadas. Resultados en: $CSV_O3"

echo "Todas las pruebas terminaron. Resultados guardados en $CSV_DIR"
