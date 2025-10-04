# analisis.py
import io
import os
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

sns.set(style="whitegrid")

# -----------------------
# Configuración: rutas
# -----------------------
# Cambia aquí las rutas a los CSV que quieras analizar
parallel_csv = "D:/edwin/Universidad/HPC/RESULTADOS/_Needles/csv/processO3.csv"
serial_csv   = "D:/edwin/Universidad/HPC/RESULTADOS/_Needles/csv/serial.csv"
# -----------------------


def read_csv_clean(path):
    """Lee un CSV y limpia comas finales / columnas vacías. Devuelve DataFrame."""
    if not os.path.exists(path):
        raise FileNotFoundError(path)
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    # eliminar líneas vacías y comas finales
    cleaned = []
    for ln in lines:
        if not ln or ln.strip() == "":
            continue
        # quitar comas finales repetidas
        while ln.endswith(","):
            ln = ln[:-1]
        cleaned.append(ln)
    txt = "\n".join(cleaned)
    df = pd.read_csv(io.StringIO(txt))
    # eliminar columnas completamente vacías (si quedaron)
    df = df.dropna(axis=1, how="all")
    return df


def normalize_columns(df):
    """Renombra columnas a los nombres esperados: repetition, threads, precision, output"""
    # mapa simple: llevar todo a lower y quitar espacios
    df = df.rename(columns={c: c.strip().lower() for c in df.columns})
    colmap = {}
    for c in df.columns:
        if "repet" in c:
            colmap[c] = "repetition"
        elif "thread" in c or "process" in c:
            colmap[c] = "threads"
        elif "prec" in c:
            colmap[c] = "precision"
        elif "out" in c or "time" in c or "output" in c:
            colmap[c] = "output"
    df = df.rename(columns=colmap)
    return df


def coerce_numeric_maybe(series):
    """
    Intenta convertir a números. Si aparecen NaNs por conversion, devuelvo strings originales.
    Si todo convierte bien, devuelvo ints.
    """
    tmp = pd.to_numeric(series, errors="coerce")
    if tmp.isnull().any():
        return series.astype(str)
    # si todos OK, devolver int
    # usar int64
    return tmp.astype("int64")


def prepare_df(df):
    """Normaliza columnas y coerciona tipos de forma segura. Devuelve DataFrame listo."""
    df = normalize_columns(df)
    # comprobar columnas mínimas
    required = {"precision", "output"}
    if not required.issubset(set(df.columns)):
        raise ValueError(f"CSV no contiene columnas requeridas. Columnas detectadas: {list(df.columns)}")
    # repetition opcional
    if "repetition" not in df.columns:
        df.insert(0, "repetition", 1)  # si falta, rellenar con 1
    # threads opcional (en secuencial puede no existir)
    if "threads" not in df.columns:
        df["threads"] = 1

    # Coercionar
    df["precision"] = coerce_numeric_maybe(df["precision"])
    # si precision es string numeric (p.ej '10000000'), coerce_numeric_maybe habría devuelto int
    df["output"] = pd.to_numeric(df["output"], errors="coerce")
    if df["output"].isnull().any():
        raise ValueError("Algunos valores de 'output' no se pudieron convertir a float. Revisa el CSV.")
    # threads: intentar numeric, si no posible dejar como string
    tmp_threads = pd.to_numeric(df["threads"], errors="coerce")
    if tmp_threads.isnull().any():
        df["threads"] = df["threads"].astype(str)
    else:
        df["threads"] = tmp_threads.astype("int64")
    return df


def plot_times(avg_times, outpath):
    plt.figure(figsize=(10,6))
    # Asegurar orden natural de precision si son numéricos
    if pd.api.types.is_numeric_dtype(avg_times["precision"]):
        order = sorted(avg_times["precision"].unique())
        avg_times_plot = avg_times.copy()
        avg_times_plot["precision"] = avg_times_plot["precision"].astype(int)
        sns.lineplot(data=avg_times_plot, x="precision", y="output", hue="threads", marker="o")
        plt.xscale("log")
    else:
        sns.lineplot(data=avg_times, x="precision", y="output", hue="threads", marker="o")
    plt.title("Tiempos promedio")
    plt.xlabel("Precisión (número de simulaciones)")
    plt.ylabel("Tiempo de ejecución (s)")
    plt.legend(title="Hilos/Procesos")
    plt.grid(True, which="both", ls="--", alpha=0.4)
    plt.tight_layout()
    plt.savefig(outpath, dpi=150)
    plt.close()


def plot_speedup(avg_times, seq_avg, outpath):
    """
    avg_times: DataFrame con columns threads, precision, output (mean)
    seq_avg: Series indexed by precision with secuential mean times
    """
    # Merge para obtener Ts para cada precision
    seq_df = seq_avg.reset_index().rename(columns={seq_avg.name or 0: "ts"})
    merged = avg_times.merge(seq_df, on="precision", how="left")
    # quitar filas sin ts
    missing = merged["ts"].isnull().sum()
    if missing > 0:
        print(f"⚠️ {missing} combinaciones no tienen tiempo secuencial para la precision correspondiente; serán omitidas en speedup.")
    merged = merged[~merged["ts"].isnull()].copy()
    if merged.empty:
        raise ValueError("No hay datos disponibles para calcular speedup (merged vacío).")

    merged["speedup"] = merged["ts"] / merged["output"]
    # Para la gráfica: x = precision (ordenada), hue = threads
    plt.figure(figsize=(10,6))
    # si precision es numerica convertir a str para barras agrupadas ordenadas
    if pd.api.types.is_numeric_dtype(merged["precision"]):
        precision_order = sorted(merged["precision"].unique())
        merged["precision_str"] = merged["precision"].astype(str)
        order = [str(p) for p in precision_order]
        sns.barplot(data=merged, x="precision_str", y="speedup", hue="threads", order=order)
        plt.xlabel("Precisión")
    else:
        sns.barplot(data=merged, x="precision", y="speedup", hue="threads")
    plt.title("Speedup comparativo (Ts / Tp)")
    plt.ylabel("Speedup")
    plt.legend(title="Hilos/Procesos")
    plt.grid(axis="y", ls="--", alpha=0.3)
    plt.tight_layout()
    plt.savefig(outpath, dpi=150)
    plt.close()


def main(parallel_csv, serial_csv):
    try:
        df_par = read_csv_clean(parallel_csv)
        df_par = prepare_df(df_par)
    except Exception as e:
        print("Error al leer/normalizar parallel_csv:", e)
        raise

    # calcular promedios en paralelo
    avg_times = df_par.groupby(["threads", "precision"], as_index=False)["output"].mean()

    # generar gráfica de tiempos
    out_times = os.path.splitext(parallel_csv)[0] + "_tiempos.png"
    plot_times(avg_times, out_times)
    print("Generado:", out_times)

    # ahora cargar secuencial y generar speedup
    try:
        df_seq = read_csv_clean(serial_csv)
        df_seq = prepare_df(df_seq)
    except Exception as e:
        print("Error al leer/normalizar serial_csv:", e)
        print("Se omitirá cálculo de speedup.")
        return

    seq_avg = df_seq.groupby("precision", as_index=False)["output"].mean()
    seq_avg = seq_avg.set_index("precision")["output"]

    out_speedup = os.path.splitext(parallel_csv)[0] + "_speedup.png"
    plot_speedup(avg_times, seq_avg, out_speedup)
    print("Generado:", out_speedup)


if __name__ == "__main__":
    main(parallel_csv, serial_csv)
