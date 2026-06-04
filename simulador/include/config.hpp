#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace pim {

// Cada cenario representa uma configuracao diferente de hardware.
// Assim conseguimos comparar varias situacoes e ver se o PIM continua vantajoso.
struct ScenarioConfig {
    std::string scenario_name;

    // Quantidade de nucleos da CPU usados no teste.
    std::size_t cpu_cores = 1;

    // Quantidade de transferencias que o barramento consegue sustentar em paralelo.
    // Aqui usamos esse campo como uma simplificacao de canais ou largura efetiva da memoria.
    std::size_t bus_parallel_transfers = 1;

    // Quantidade de unidades PIM trabalhando em paralelo.
    std::size_t pim_units = 1;

    // Latencias basicas do modelo.
    double bus_transfer_latency_ns = 5.0;
    double cpu_add_latency_ns = 0.5;
    double pim_add_latency_ns = 2.0;

    // Consumo energetico basico do modelo.
    double bus_transfer_energy_pj = 20.0;
    double cpu_add_energy_pj = 1.0;
    double pim_add_energy_pj = 3.0;

    // Overhead adicional da CPU quando ha paralelizacao.
    double cpu_parallel_overhead_ns = 0.0;
    double cpu_parallel_overhead_pj = 0.0;

    // Overhead fixo para disparar uma operacao PIM.
    double pim_command_overhead_ns = 500.0;
    double pim_command_overhead_pj = 100.0;
};

// Esta estrutura guarda todos os parametros gerais do experimento.
struct SimulationConfig {
    // Cada elemento do vetor sera tratado como double.
    std::size_t element_size_bytes = sizeof(double);

    // Tamanhos de entrada que serao testados.
    std::vector<std::size_t> vector_sizes = {1000, 10000, 100000, 1000000, 10000000, 100000000};

    // Lista de cenarios que serao executados.
    std::vector<ScenarioConfig> scenarios;
};

// Retorna a configuracao padrao do simulador.
SimulationConfig defaultConfig();

}  // namespace pim

#endif
