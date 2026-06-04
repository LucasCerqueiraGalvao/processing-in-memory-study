#ifndef SIMULATOR_HPP
#define SIMULATOR_HPP

#include "config.hpp"

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

namespace pim {

// Guarda as metricas de uma arquitetura para um tamanho N especifico.
struct SimulationResult {
    std::size_t vector_size;
    std::size_t transferred_bytes;
    double total_time_ns;
    double total_energy_pj;
};

// Guarda o resultado comparativo entre CPU+RAM e PIM para o mesmo N e para o mesmo cenario.
struct ComparisonRow {
    std::string scenario_name;
    std::size_t cpu_cores;
    std::size_t bus_parallel_transfers;
    std::size_t pim_units;
    SimulationResult traditional;
    SimulationResult pim;
    double speedup;
    double energy_reduction_percent;
};

// Resume cada cenario para facilitar a interpretacao dos testes.
struct ScenarioSummary {
    std::string scenario_name;
    std::size_t cpu_cores;
    std::size_t bus_parallel_transfers;
    std::size_t pim_units;
    std::size_t first_pim_win_vector_size;
    std::size_t pim_win_count;
    std::size_t total_tests;
    double largest_speedup;
    double largest_energy_reduction_percent;
};

// Simula a soma vetorial no modelo tradicional.
SimulationResult simulateTraditionalVectorAdd(
    std::size_t vector_size,
    const ScenarioConfig& scenario,
    std::size_t element_size_bytes);

// Simula a soma vetorial em PIM.
SimulationResult simulatePIMVectorAdd(
    std::size_t vector_size,
    const ScenarioConfig& scenario,
    std::size_t element_size_bytes);

// Executa a comparacao para todos os cenarios e tamanhos definidos na configuracao.
std::vector<ComparisonRow> runComparison(const SimulationConfig& config);

// Gera um resumo por cenario para mostrar quando o PIM passa a ganhar.
std::vector<ScenarioSummary> summarizeScenarios(const std::vector<ComparisonRow>& rows);

// Mostra os parametros usados no experimento.
void printConfigSummary(const SimulationConfig& config, std::ostream& out);

// Mostra uma tabela comparativa simples no terminal.
void printTable(const std::vector<ComparisonRow>& rows, std::ostream& out);

// Mostra um resumo por cenario.
void printScenarioSummary(const std::vector<ScenarioSummary>& summaries, std::ostream& out);

// Salva os resultados completos em CSV para usar no Colab ou no artigo.
void writeCsv(const std::vector<ComparisonRow>& rows, const std::string& path);

// Salva o resumo por cenario em CSV.
void writeScenarioSummaryCsv(const std::vector<ScenarioSummary>& summaries, const std::string& path);

}  // namespace pim

#endif
