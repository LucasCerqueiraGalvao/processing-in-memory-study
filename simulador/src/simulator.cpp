#include "simulator.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace pim {

SimulationConfig defaultConfig() {
    SimulationConfig config;

    // Grade principal de testes.
    // Aqui variamos a CPU de 1 ate 32 nucleos e o barramento de 1 ate 8 canais efetivos.
    const std::vector<std::size_t> cpu_core_options = {1, 2, 4, 8, 16, 32};
    const std::vector<std::size_t> bus_parallel_options = {1, 2, 4, 8};
    const std::vector<std::size_t> pim_unit_options = {1, 2, 4};

    for (const std::size_t bus_parallel : bus_parallel_options) {
        for (const std::size_t cpu_cores : cpu_core_options) {
            for (const std::size_t pim_units : pim_unit_options) {
                ScenarioConfig scenario;

                scenario.scenario_name =
                    "CPU" + std::to_string(cpu_cores) +
                    "_Bus" + std::to_string(bus_parallel) +
                    "_PIM" + std::to_string(pim_units);

                scenario.cpu_cores = cpu_cores;
                scenario.bus_parallel_transfers = bus_parallel;
                scenario.pim_units = pim_units;

                scenario.bus_transfer_latency_ns = 5.0;
                scenario.cpu_add_latency_ns = 0.5;
                scenario.pim_add_latency_ns = 2.0;

                scenario.bus_transfer_energy_pj = 20.0;
                scenario.cpu_add_energy_pj = 1.0;
                scenario.pim_add_energy_pj = 3.0;

                // Overhead pequeno para representar custo de coordenacao entre nucleos.
                scenario.cpu_parallel_overhead_ns = 120.0 * static_cast<double>(cpu_cores - 1);
                scenario.cpu_parallel_overhead_pj = 30.0 * static_cast<double>(cpu_cores - 1);

                scenario.pim_command_overhead_ns = 500.0;
                scenario.pim_command_overhead_pj = 100.0;

                config.scenarios.push_back(scenario);
            }
        }
    }

    return config;
}

namespace {

double toMilliseconds(double time_ns) {
    return time_ns / 1e6;
}

double toMillijoules(double energy_pj) {
    return energy_pj / 1e9;
}

double toMebibytes(std::size_t bytes) {
    return static_cast<double>(bytes) / (1024.0 * 1024.0);
}

void printTableHeader(std::ostream& out) {
    out << std::left
        << std::setw(12) << "N"
        << std::setw(16) << "CPU ms"
        << std::setw(16) << "PIM ms"
        << std::setw(14) << "Speedup"
        << std::setw(18) << "CPU mJ"
        << std::setw(18) << "PIM mJ"
        << std::setw(18) << "Reducao %"
        << std::setw(18) << "CPU MiB"
        << std::setw(18) << "PIM MiB"
        << '\n';

    out << std::string(130, '-') << '\n';
}

}  // namespace

SimulationResult simulateTraditionalVectorAdd(
    std::size_t vector_size,
    const ScenarioConfig& scenario,
    std::size_t element_size_bytes) {
    // No modelo tradicional, cada elemento gera 3 transferencias:
    // leitura de A, leitura de B e escrita de C.
    const std::size_t transfers_per_element = 3;

    // Total de bytes movimentados entre memoria e CPU.
    const std::size_t transferred_bytes = transfers_per_element * vector_size * element_size_bytes;

    // Mais nucleos ajudam na parte de computacao.
    const double cpu_compute_time_ns =
        static_cast<double>(vector_size) * scenario.cpu_add_latency_ns / static_cast<double>(scenario.cpu_cores);

    // Mais canais ou mais paralelismo de memoria ajudam na transferencia.
    const double transfer_time_ns =
        static_cast<double>(vector_size) * transfers_per_element * scenario.bus_transfer_latency_ns /
        static_cast<double>(scenario.bus_parallel_transfers);

    // Tempo total = transferencia + computacao + overhead de coordenacao paralela.
    const double total_time_ns = transfer_time_ns + cpu_compute_time_ns + scenario.cpu_parallel_overhead_ns;

    // Energia total = energia das transferencias + energia das somas + overhead paralelo.
    const double total_energy_pj =
        static_cast<double>(vector_size) *
            (transfers_per_element * scenario.bus_transfer_energy_pj + scenario.cpu_add_energy_pj) +
        scenario.cpu_parallel_overhead_pj;

    return SimulationResult{
        vector_size,
        transferred_bytes,
        total_time_ns,
        total_energy_pj};
}

SimulationResult simulatePIMVectorAdd(
    std::size_t vector_size,
    const ScenarioConfig& scenario,
    std::size_t /*element_size_bytes*/) {
    // No modelo PIM, o calculo acontece no lado da memoria.
    const std::size_t transferred_bytes = 0;

    // Mais unidades PIM diminuem o tempo efetivo por elemento.
    const double pim_compute_time_ns =
        static_cast<double>(vector_size) * scenario.pim_add_latency_ns / static_cast<double>(scenario.pim_units);

    // Tempo total = overhead para disparar a operacao + tempo efetivo de computacao.
    const double total_time_ns = scenario.pim_command_overhead_ns + pim_compute_time_ns;

    // Energia total = overhead fixo + energia das operacoes em PIM.
    const double total_energy_pj =
        scenario.pim_command_overhead_pj + static_cast<double>(vector_size) * scenario.pim_add_energy_pj;

    return SimulationResult{
        vector_size,
        transferred_bytes,
        total_time_ns,
        total_energy_pj};
}

std::vector<ComparisonRow> runComparison(const SimulationConfig& config) {
    std::vector<ComparisonRow> rows;
    rows.reserve(config.vector_sizes.size() * config.scenarios.size());

    for (const ScenarioConfig& scenario : config.scenarios) {
        for (const std::size_t vector_size : config.vector_sizes) {
            const SimulationResult traditional =
                simulateTraditionalVectorAdd(vector_size, scenario, config.element_size_bytes);

            const SimulationResult pim =
                simulatePIMVectorAdd(vector_size, scenario, config.element_size_bytes);

            const double speedup =
                (pim.total_time_ns > 0.0) ? (traditional.total_time_ns / pim.total_time_ns) : 0.0;

            const double energy_reduction_percent =
                (traditional.total_energy_pj > 0.0)
                    ? ((traditional.total_energy_pj - pim.total_energy_pj) / traditional.total_energy_pj) * 100.0
                    : 0.0;

            rows.push_back(ComparisonRow{
                scenario.scenario_name,
                scenario.cpu_cores,
                scenario.bus_parallel_transfers,
                scenario.pim_units,
                traditional,
                pim,
                speedup,
                energy_reduction_percent});
        }
    }

    return rows;
}

std::vector<ScenarioSummary> summarizeScenarios(const std::vector<ComparisonRow>& rows) {
    std::vector<ScenarioSummary> summaries;

    std::size_t index = 0;
    while (index < rows.size()) {
        const ComparisonRow& first_row = rows[index];

        ScenarioSummary summary{};
        summary.scenario_name = first_row.scenario_name;
        summary.cpu_cores = first_row.cpu_cores;
        summary.bus_parallel_transfers = first_row.bus_parallel_transfers;
        summary.pim_units = first_row.pim_units;
        summary.first_pim_win_vector_size = 0;
        summary.pim_win_count = 0;
        summary.total_tests = 0;
        summary.largest_speedup = 0.0;
        summary.largest_energy_reduction_percent = 0.0;

        while (index < rows.size() && rows[index].scenario_name == summary.scenario_name) {
            const ComparisonRow& row = rows[index];

            summary.total_tests += 1;
            if (row.speedup > 1.0) {
                summary.pim_win_count += 1;
                if (summary.first_pim_win_vector_size == 0) {
                    summary.first_pim_win_vector_size = row.traditional.vector_size;
                }
            }

            summary.largest_speedup = row.speedup;
            summary.largest_energy_reduction_percent = row.energy_reduction_percent;

            index += 1;
        }

        summaries.push_back(summary);
    }

    return summaries;
}

void printConfigSummary(const SimulationConfig& config, std::ostream& out) {
    out << "Simulador Analitico PIM x CPU+RAM\n";
    out << "Carga de trabalho: soma vetorial\n";
    out << "Tamanho do elemento: " << config.element_size_bytes << " bytes\n";
    out << "Quantidade de tamanhos N: " << config.vector_sizes.size() << "\n";
    out << "Quantidade de cenarios: " << config.scenarios.size() << "\n\n";

    out << "Grade principal de comparacao:\n";
    out << "- CPU cores: 1, 2, 4, 8, 16, 32\n";
    out << "- Paralelismo do barramento: 1, 2, 4, 8\n";
    out << "- Unidades PIM: 1, 2 e 4 em todos os cenarios\n\n";
}

void printTable(const std::vector<ComparisonRow>& rows, std::ostream& out) {
    out << std::fixed << std::setprecision(4);

    std::string current_scenario;

    for (const ComparisonRow& row : rows) {
        if (row.scenario_name != current_scenario) {
            current_scenario = row.scenario_name;

            out << "\nCenario: " << row.scenario_name << '\n';
            out << "CPU cores: " << row.cpu_cores
                << " | Paralelismo do barramento: " << row.bus_parallel_transfers
                << " | Unidades PIM: " << row.pim_units << '\n';

            printTableHeader(out);
        }

        out << std::left
            << std::setw(12) << row.traditional.vector_size
            << std::setw(16) << toMilliseconds(row.traditional.total_time_ns)
            << std::setw(16) << toMilliseconds(row.pim.total_time_ns)
            << std::setw(14) << row.speedup
            << std::setw(18) << toMillijoules(row.traditional.total_energy_pj)
            << std::setw(18) << toMillijoules(row.pim.total_energy_pj)
            << std::setw(18) << row.energy_reduction_percent
            << std::setw(18) << toMebibytes(row.traditional.transferred_bytes)
            << std::setw(18) << toMebibytes(row.pim.transferred_bytes)
            << '\n';
    }

    out << '\n';
    out << "Observacao: o modelo tradicional considera 3 transferencias por elemento.\n";
    out << "Ja o modelo PIM considera a soma acontecendo no lado da memoria.\n";
    out << "Agora os testes cobrem uma grade sistematica de nucleos e memoria.\n";
}

void printScenarioSummary(const std::vector<ScenarioSummary>& summaries, std::ostream& out) {
    out << "\nResumo por cenario\n";
    out << std::left
        << std::setw(22) << "Cenario"
        << std::setw(10) << "Cores"
        << std::setw(10) << "Bus"
        << std::setw(10) << "PIM"
        << std::setw(14) << "Vitorias"
        << std::setw(18) << "Primeira vitoria"
        << std::setw(16) << "Speedup max N"
        << std::setw(16) << "Energia max N"
        << '\n';

    out << std::string(116, '-') << '\n';
    out << std::fixed << std::setprecision(4);

    std::size_t pim_wins_at_largest_n = 0;

    for (const ScenarioSummary& summary : summaries) {
        if (summary.largest_speedup > 1.0) {
            pim_wins_at_largest_n += 1;
        }

        out << std::left
            << std::setw(22) << summary.scenario_name
            << std::setw(10) << summary.cpu_cores
            << std::setw(10) << summary.bus_parallel_transfers
            << std::setw(10) << summary.pim_units
            << std::setw(14) << (std::to_string(summary.pim_win_count) + "/" + std::to_string(summary.total_tests))
            << std::setw(18) << (summary.first_pim_win_vector_size == 0 ? "Nunca" : std::to_string(summary.first_pim_win_vector_size))
            << std::setw(16) << summary.largest_speedup
            << std::setw(16) << summary.largest_energy_reduction_percent
            << '\n';
    }

    out << '\n';
    out << "PIM vence no maior N em " << pim_wins_at_largest_n
        << " de " << summaries.size() << " cenarios.\n";
}

void writeCsv(const std::vector<ComparisonRow>& rows, const std::string& path) {
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("Nao foi possivel criar o arquivo CSV: " + path);
    }

    file << "scenario_name,"
         << "cpu_cores,"
         << "bus_parallel_transfers,"
         << "pim_units,"
         << "vector_size,"
         << "traditional_time_ns,"
         << "pim_time_ns,"
         << "traditional_energy_pj,"
         << "pim_energy_pj,"
         << "traditional_transferred_bytes,"
         << "pim_transferred_bytes,"
         << "speedup,"
         << "energy_reduction_percent\n";

    file << std::fixed << std::setprecision(6);

    for (const ComparisonRow& row : rows) {
        file << row.scenario_name << ','
             << row.cpu_cores << ','
             << row.bus_parallel_transfers << ','
             << row.pim_units << ','
             << row.traditional.vector_size << ','
             << row.traditional.total_time_ns << ','
             << row.pim.total_time_ns << ','
             << row.traditional.total_energy_pj << ','
             << row.pim.total_energy_pj << ','
             << row.traditional.transferred_bytes << ','
             << row.pim.transferred_bytes << ','
             << row.speedup << ','
             << row.energy_reduction_percent << '\n';
    }
}

void writeScenarioSummaryCsv(const std::vector<ScenarioSummary>& summaries, const std::string& path) {
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("Nao foi possivel criar o arquivo CSV de resumo: " + path);
    }

    file << "scenario_name,"
         << "cpu_cores,"
         << "bus_parallel_transfers,"
         << "pim_units,"
         << "pim_win_count,"
         << "total_tests,"
         << "first_pim_win_vector_size,"
         << "largest_speedup,"
         << "largest_energy_reduction_percent\n";

    file << std::fixed << std::setprecision(6);

    for (const ScenarioSummary& summary : summaries) {
        file << summary.scenario_name << ','
             << summary.cpu_cores << ','
             << summary.bus_parallel_transfers << ','
             << summary.pim_units << ','
             << summary.pim_win_count << ','
             << summary.total_tests << ','
             << summary.first_pim_win_vector_size << ','
             << summary.largest_speedup << ','
             << summary.largest_energy_reduction_percent << '\n';
    }
}

}  // namespace pim
