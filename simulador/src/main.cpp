#include "simulator.hpp"

#include <exception>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    try {
        // Carrega os parametros padrao definidos em config.hpp.
        pim::SimulationConfig config = pim::defaultConfig();

        // Permite escolher o nome do CSV na linha de comando.
        // Se nada for informado, usa "resultados_pim.csv".
        const std::string csv_path = (argc > 1) ? argv[1] : "resultados_pim.csv";
        const std::string summary_csv_path = "resumo_cenarios_pim.csv";

        // Executa todas as simulacoes para os tamanhos N definidos e para todos os cenarios.
        const std::vector<pim::ComparisonRow> results = pim::runComparison(config);
        const std::vector<pim::ScenarioSummary> summaries = pim::summarizeScenarios(results);

        // Mostra os parametros do experimento.
        pim::printConfigSummary(config, std::cout);

        // Mostra um resumo indicando em quais situacoes o PIM passa a vencer.
        pim::printScenarioSummary(summaries, std::cout);

        // Salva os resultados em CSV para usar no artigo ou no Colab.
        pim::writeCsv(results, csv_path);
        pim::writeScenarioSummaryCsv(summaries, summary_csv_path);

        std::cout << "\nArquivo CSV gerado em: " << csv_path << '\n';
        std::cout << "Arquivo de resumo gerado em: " << summary_csv_path << '\n';
        std::cout << "Detalhes completos por N ficaram salvos nos CSVs.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Erro: " << error.what() << '\n';
        return 1;
    }
}
