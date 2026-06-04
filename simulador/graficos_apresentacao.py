from __future__ import annotations

import argparse
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
import pandas as pd


ROOT = Path(__file__).resolve().parent


def save_figure(fig: plt.Figure, stem: str, output_dir: Path) -> None:
    png_path = output_dir / f"{stem}.png"
    pdf_path = output_dir / f"{stem}.pdf"
    fig.savefig(png_path, dpi=300, bbox_inches="tight")
    fig.savefig(pdf_path, bbox_inches="tight")
    plt.close(fig)
    print(f"Salvo: {png_path}")
    print(f"Salvo: {pdf_path}")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Gera os graficos mais didaticos para a apresentacao.")
    parser.add_argument("--entrada", type=Path, default=ROOT / "saida")
    parser.add_argument("--saida", type=Path, default=ROOT / "saida" / "figuras_apresentacao")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    input_dir = args.entrada.resolve()
    output_dir = args.saida.resolve()
    output_dir.mkdir(parents=True, exist_ok=True)

    df = pd.read_csv(input_dir / "resultados_pim.csv")
    df["traditional_time_ms"] = df["traditional_time_ns"] / 1e6
    df["pim_time_ms"] = df["pim_time_ns"] / 1e6

    base_df = df[(df["cpu_cores"] == 1) & (df["bus_parallel_transfers"] == 1)].copy()

    fig, ax = plt.subplots(figsize=(8.5, 5.5))
    cpu_group = base_df[base_df["pim_units"] == 1].sort_values("vector_size")
    ax.plot(cpu_group["vector_size"], cpu_group["traditional_time_ms"], marker="o", linewidth=2.4, label="CPU + RAM")
    for pim_units in [1, 2, 4]:
        group = base_df[base_df["pim_units"] == pim_units].sort_values("vector_size")
        ax.plot(group["vector_size"], group["pim_time_ms"], marker="o", linewidth=2, label=f"PIM{pim_units}")
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("Tamanho do vetor (N)")
    ax.set_ylabel("Latencia total estimada (ms)")
    ax.set_title("Grafico Classico 01 - Crescimento do tempo no cenario base (CPU1, Bus1)")
    ax.grid(True, which="both", linestyle="--", alpha=0.4)
    ax.legend()
    fig.tight_layout()
    save_figure(fig, "fig_artigo_06_tempo_vs_n_cenario_base", output_dir)

    scenarios_to_show = [
        "CPU1_Bus1_PIM1",
        "CPU4_Bus4_PIM1",
        "CPU8_Bus8_PIM1",
    ]
    labels = {
        "CPU1_Bus1_PIM1": "Cenario favoravel ao PIM (CPU1, Bus1)",
        "CPU4_Bus4_PIM1": "Cenario intermediario (CPU4, Bus4)",
        "CPU8_Bus8_PIM1": "Cenario dificil para o PIM (CPU8, Bus8)",
    }

    fig, ax = plt.subplots(figsize=(8.5, 5.5))
    for scenario_name in scenarios_to_show:
        group = df[df["scenario_name"] == scenario_name].sort_values("vector_size")
        ax.plot(group["vector_size"], group["speedup"], marker="o", linewidth=2, label=labels[scenario_name])
    ax.axhline(1.0, color="black", linestyle="--", linewidth=1)
    ax.set_xscale("log")
    ax.set_xlabel("Tamanho do vetor (N)")
    ax.set_ylabel("Speedup do PIM1")
    ax.set_title("Grafico Classico 02 - Evolucao do ganho do PIM1 conforme N aumenta")
    ax.grid(True, which="both", linestyle="--", alpha=0.4)
    ax.legend()
    fig.tight_layout()
    save_figure(fig, "fig_artigo_07_evolucao_speedup_pim1_conforme_n", output_dir)

    hard_df = df[(df["cpu_cores"] == 8) & (df["bus_parallel_transfers"] == 8)].copy()

    fig, ax = plt.subplots(figsize=(8.5, 5.5))
    for pim_units in [1, 2, 4]:
        group = hard_df[hard_df["pim_units"] == pim_units].sort_values("vector_size")
        ax.plot(group["vector_size"], group["speedup"], marker="o", linewidth=2, label=f"PIM{pim_units}")
    ax.axhline(1.0, color="black", linestyle="--", linewidth=1)
    ax.set_xscale("log")
    ax.set_xlabel("Tamanho do vetor (N)")
    ax.set_ylabel("Speedup do PIM")
    ax.set_title("Grafico Classico 03 - Efeito de PIM1, PIM2 e PIM4 no cenario CPU8, Bus8")
    ax.grid(True, which="both", linestyle="--", alpha=0.4)
    ax.legend()
    fig.tight_layout()
    save_figure(fig, "fig_artigo_08_comparacao_pim1_pim2_pim4_cenario_dificil", output_dir)

    largest_n = df["vector_size"].max()
    hard_largest_df = hard_df[hard_df["vector_size"] == largest_n].sort_values("pim_units")
    labels_x = ["CPU + RAM", "PIM1", "PIM2", "PIM4"]
    values_ms = [
        hard_largest_df["traditional_time_ms"].iloc[0],
        hard_largest_df[hard_largest_df["pim_units"] == 1]["pim_time_ms"].iloc[0],
        hard_largest_df[hard_largest_df["pim_units"] == 2]["pim_time_ms"].iloc[0],
        hard_largest_df[hard_largest_df["pim_units"] == 4]["pim_time_ms"].iloc[0],
    ]

    fig, ax = plt.subplots(figsize=(8.5, 5.5))
    bars = ax.bar(labels_x, values_ms, color=["#233d4d", "#4d908e", "#90be6d", "#f8961e"])
    for bar, value in zip(bars, values_ms):
        ax.text(bar.get_x() + bar.get_width() / 2, value, f"{value:.2f}", ha="center", va="bottom")
    ax.set_ylabel("Latencia total estimada (ms)")
    ax.set_title(f"Grafico Classico 04 - Comparacao direta no maior N (CPU8, Bus8, N = {largest_n})")
    ax.grid(True, axis="y", linestyle="--", alpha=0.4)
    fig.tight_layout()
    save_figure(fig, "fig_artigo_09_barras_tempo_maior_n_cenario_dificil", output_dir)

    print(f"Figuras da apresentacao geradas em: {output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
