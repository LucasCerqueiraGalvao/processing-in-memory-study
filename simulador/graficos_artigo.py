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
    parser = argparse.ArgumentParser(description="Gera as figuras finais usadas no artigo.")
    parser.add_argument("--entrada", type=Path, default=ROOT / "saida")
    parser.add_argument("--saida", type=Path, default=ROOT / "saida" / "figuras_artigo")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    input_dir = args.entrada.resolve()
    output_dir = args.saida.resolve()
    output_dir.mkdir(parents=True, exist_ok=True)

    df = pd.read_csv(input_dir / "resultados_pim.csv")
    summary_df = pd.read_csv(input_dir / "resumo_cenarios_pim.csv")

    df["traditional_time_ms"] = df["traditional_time_ns"] / 1e6
    df["pim_time_ms"] = df["pim_time_ns"] / 1e6
    largest_n = df["vector_size"].max()

    pim1_summary = summary_df[summary_df["pim_units"] == 1].copy()
    pivot_speedup_pim1 = pim1_summary.pivot(
        index="cpu_cores",
        columns="bus_parallel_transfers",
        values="largest_speedup",
    )

    fig, ax = plt.subplots(figsize=(7.5, 5.5))
    image = ax.imshow(pivot_speedup_pim1.values, cmap="YlGnBu", aspect="auto")
    ax.set_title(f"Figura 01 - Speedup do PIM1 no maior tamanho de entrada (N = {largest_n})")
    ax.set_xlabel("Paralelismo do barramento")
    ax.set_ylabel("Nucleos da CPU")
    ax.set_xticks(range(len(pivot_speedup_pim1.columns)))
    ax.set_xticklabels(pivot_speedup_pim1.columns)
    ax.set_yticks(range(len(pivot_speedup_pim1.index)))
    ax.set_yticklabels(pivot_speedup_pim1.index)
    for i in range(pivot_speedup_pim1.shape[0]):
        for j in range(pivot_speedup_pim1.shape[1]):
            ax.text(j, i, f"{pivot_speedup_pim1.values[i, j]:.2f}", ha="center", va="center", color="black")
    fig.colorbar(image, ax=ax, fraction=0.046, pad=0.04, label="Speedup")
    fig.tight_layout()
    save_figure(fig, "fig_artigo_01_heatmap_speedup_pim1_maior_n", output_dir)

    pivot_wins_pim1 = pim1_summary.pivot(
        index="cpu_cores",
        columns="bus_parallel_transfers",
        values="pim_win_count",
    )

    fig, ax = plt.subplots(figsize=(7.5, 5.5))
    image = ax.imshow(
        pivot_wins_pim1.values,
        cmap="OrRd",
        aspect="auto",
        vmin=0,
        vmax=pim1_summary["total_tests"].max(),
    )
    ax.set_title("Figura 02 - Quantidade de vitorias do PIM1 por cenario")
    ax.set_xlabel("Paralelismo do barramento")
    ax.set_ylabel("Nucleos da CPU")
    ax.set_xticks(range(len(pivot_wins_pim1.columns)))
    ax.set_xticklabels(pivot_wins_pim1.columns)
    ax.set_yticks(range(len(pivot_wins_pim1.index)))
    ax.set_yticklabels(pivot_wins_pim1.index)
    for i in range(pivot_wins_pim1.shape[0]):
        for j in range(pivot_wins_pim1.shape[1]):
            wins_value = int(pivot_wins_pim1.values[i, j])
            ax.text(j, i, f"{wins_value}/6", ha="center", va="center", color="black")
    fig.colorbar(image, ax=ax, fraction=0.046, pad=0.04, label="Numero de vitorias")
    fig.tight_layout()
    save_figure(fig, "fig_artigo_02_heatmap_vitorias_pim1", output_dir)

    pim1_largest_df = df[(df["vector_size"] == largest_n) & (df["pim_units"] == 1)].copy()

    fig, ax = plt.subplots(figsize=(8.5, 5.5))
    for bus_parallel, group in pim1_largest_df.groupby("bus_parallel_transfers"):
        group = group.sort_values("cpu_cores")
        ax.plot(group["cpu_cores"], group["speedup"], marker="o", linewidth=2, label=f"Barramento {bus_parallel}")
    ax.axhline(1.0, color="black", linestyle="--", linewidth=1)
    ax.set_xscale("log", base=2)
    ax.set_xticks([1, 2, 4, 8, 16, 32], [1, 2, 4, 8, 16, 32])
    ax.set_xlabel("Nucleos da CPU")
    ax.set_ylabel("Speedup do PIM1")
    ax.set_title(f"Figura 03 - Efeito do numero de nucleos no speedup do PIM1 (N = {largest_n})")
    ax.grid(True, which="both", linestyle="--", alpha=0.4)
    ax.legend(title="Memoria tradicional")
    fig.tight_layout()
    save_figure(fig, "fig_artigo_03_speedup_pim1_por_nucleos_e_barramento", output_dir)

    bus8_pim1_df = df[(df["bus_parallel_transfers"] == 8) & (df["pim_units"] == 1)].copy()

    fig, ax = plt.subplots(figsize=(8.5, 5.5))
    for cpu_cores, group in bus8_pim1_df.groupby("cpu_cores"):
        group = group.sort_values("vector_size")
        ax.plot(group["vector_size"], group["speedup"], marker="o", linewidth=2, label=f"{cpu_cores} nucleos")
    ax.axhline(1.0, color="black", linestyle="--", linewidth=1)
    ax.set_xscale("log")
    ax.set_xlabel("Tamanho do vetor (N)")
    ax.set_ylabel("Speedup do PIM1")
    ax.set_title("Figura 04 - Fronteira de vitoria do PIM1 no cenario de barramento 8")
    ax.grid(True, which="both", linestyle="--", alpha=0.4)
    ax.legend(title="CPU")
    fig.tight_layout()
    save_figure(fig, "fig_artigo_04_fronteira_pim1_bus8_ao_longo_de_n", output_dir)

    bus8_df = df[(df["vector_size"] == largest_n) & (df["bus_parallel_transfers"] == 8)].copy()

    fig, ax = plt.subplots(figsize=(8.5, 5.5))
    for pim_units, group in bus8_df.groupby("pim_units"):
        group = group.sort_values("cpu_cores")
        ax.plot(group["cpu_cores"], group["speedup"], marker="o", linewidth=2, label=f"PIM{pim_units}")
    ax.axhline(1.0, color="black", linestyle="--", linewidth=1)
    ax.set_xscale("log", base=2)
    ax.set_xticks([1, 2, 4, 8, 16, 32], [1, 2, 4, 8, 16, 32])
    ax.set_xlabel("Nucleos da CPU")
    ax.set_ylabel("Speedup do PIM")
    ax.set_title(f"Figura 05 - Efeito de aumentar as unidades PIM no barramento 8 (N = {largest_n})")
    ax.grid(True, which="both", linestyle="--", alpha=0.4)
    ax.legend(title="Configuracao PIM")
    fig.tight_layout()
    save_figure(fig, "fig_artigo_05_impacto_pim1_pim2_pim4_no_barramento_8", output_dir)

    print(f"Figuras do artigo geradas em: {output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
