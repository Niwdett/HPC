#!/bin/bash

# Directorio de salida
OUTPUT_DIR="../csv"
mkdir -p "$OUTPUT_DIR"

# Ejecutables
PROCESS="./dartboard_process"
PROCESSO3="./dartboard_processO3"

# Valores de precisión (número de dardos)
PRECISIONS=(10000 1000000 100000000)

# Valores de procesos
PROCESSES=(2 4 6 8 10 12)

# Número de repeticiones
REPS=5

# Archivos CSV
CSV_PROCESS="$OUTPUT_DIR/process.csv"
CSV_PROCESSO3="$OUTPUT_DIR/processO3.csv"

# Compilar programas
echo "Compilando programas con procesos..."
gcc -o dartboard_process ../dartboard_process.c
gcc -o dartboard_processO3 ../dartboard_process.c -O3

# Inicializar archivos CSV
echo "repetition,process,precision,time" >"$CSV_PROCESS"
echo "repetition,process,precision,time" >"$CSV_PROCESSO3"

echo "Iniciando pruebas con procesos..."

# Función para ejecutar pruebas con procesos
run_tests_process() {
  local program=$1
  local csv_file=$2
  for process in "${PROCESSES[@]}"; do
    for precision in "${PRECISIONS[@]}"; do
      for ((rep = 1; rep <= REPS; rep++)); do
        echo "Ejecutando $program con process=$process, precision=$precision (repetition=$rep)..."
        time_output=$($program "$precision" "$process")
        echo "$rep,$process,$precision,$time_output" >>"$csv_file"
      done
    done
  done
}

# Ejecutar para process y processO3
run_tests_process "$PROCESS" "$CSV_PROCESS"
run_tests_process "$PROCESSO3" "$CSV_PROCESSO3"

echo "✅ Pruebas con procesos completadas. Resultados guardados en $OUTPUT_DIR"
