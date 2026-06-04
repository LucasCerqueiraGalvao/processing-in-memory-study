from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent
OUTPUT_DIR = ROOT / "saida"
BINARY_NAME = "simulador_pim.exe" if sys.platform.startswith("win") else "simulador_pim"
BINARY_PATH = OUTPUT_DIR / BINARY_NAME
RESULTS_PATH = OUTPUT_DIR / "resultados_pim.csv"
SUMMARY_PATH = OUTPUT_DIR / "resumo_cenarios_pim.csv"


def run_command(command: list[str], cwd: Path) -> None:
    print("$", " ".join(command))
    subprocess.run(command, cwd=cwd, check=True)


def find_cpp_compiler() -> str:
    for candidate in ("g++", "clang++", "c++"):
        if shutil.which(candidate):
            return candidate
    raise RuntimeError("Nenhum compilador C++ foi encontrado. Instale g++ ou clang++ para executar o simulador.")


def compile_simulator() -> None:
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    compiler = find_cpp_compiler()
    command = [
        compiler,
        "-std=c++17",
        "-O2",
        str(ROOT / "src" / "main.cpp"),
        str(ROOT / "src" / "simulator.cpp"),
        "-I",
        str(ROOT / "include"),
        "-o",
        str(BINARY_PATH),
    ]
    run_command(command, ROOT)


def execute_simulator() -> None:
    run_command([str(BINARY_PATH), RESULTS_PATH.name], OUTPUT_DIR)


def run_plot_script(script_name: str, output_name: str) -> None:
    command = [
        sys.executable,
        str(ROOT / script_name),
        "--entrada",
        str(OUTPUT_DIR),
        "--saida",
        str(OUTPUT_DIR / output_name),
    ]
    run_command(command, ROOT)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Compila o simulador, executa todos os cenarios e gera os graficos opcionais."
    )
    parser.add_argument(
        "--sem-graficos",
        action="store_true",
        help="Executa apenas a simulacao e gera os CSVs.",
    )
    parser.add_argument(
        "--graficos",
        choices=("todos", "artigo", "apresentacao"),
        default="todos",
        help="Escolhe quais graficos gerar quando a etapa visual estiver habilitada.",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()

    compile_simulator()
    execute_simulator()

    if not args.sem_graficos:
        if args.graficos in ("todos", "artigo"):
            run_plot_script("graficos_artigo.py", "figuras_artigo")
        if args.graficos in ("todos", "apresentacao"):
            run_plot_script("graficos_apresentacao.py", "figuras_apresentacao")

    print()
    print(f"Resultados completos: {RESULTS_PATH}")
    print(f"Resumo por cenario: {SUMMARY_PATH}")
    if not args.sem_graficos:
        if args.graficos in ("todos", "artigo"):
            print(f"Figuras para o artigo: {OUTPUT_DIR / 'figuras_artigo'}")
        if args.graficos in ("todos", "apresentacao"):
            print(f"Figuras para a apresentacao: {OUTPUT_DIR / 'figuras_apresentacao'}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except subprocess.CalledProcessError as error:
        print(f"Erro ao executar comando externo: {error}", file=sys.stderr)
        raise SystemExit(error.returncode) from error
    except RuntimeError as error:
        print(f"Erro: {error}", file=sys.stderr)
        raise SystemExit(1) from error
