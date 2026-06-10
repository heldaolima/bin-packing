#include <iostream>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <chrono>
#include <string>
#include <vector>
#include "data-structures/instance.hpp"
#include "ils.hpp"
#include "generative/ffd.hpp"

namespace fs = std::filesystem;

struct Result {
  std::string filename;
  int numItems;
  int capacity;
  int lowerBound;  // limite inferior trivial: ceil(soma dos pesos / capacidade)
  int ffdBins;     // bins da solução inicial (First Fit Decreasing)
  int ilsBins;     // bins da solução final (ILS)
  double seconds;  // tempo gasto pelo ILS
};

// Limite inferior L1: nenhuma solução pode usar menos bins do que isto.
static int lowerBound(const Instance& instance) {
  long long total = 0;
  for (const Item& item : instance.getItems()) total += item.weight;
  int cap = instance.getBinCapacity();
  return (int)((total + cap - 1) / cap);
}

// Resolve o argumento de caminho em uma lista de arquivos de instância.
static std::vector<std::string> collectInstances(const std::string& target) {
  std::vector<std::string> paths;
  if (!fs::exists(target)) {
    std::cerr << "ERRO: caminho inexistente: " << target << "\n";
    exit(1);
  }
  if (fs::is_directory(target)) {
    for (const auto& entry : fs::directory_iterator(target)) {
      if (entry.is_regular_file()) paths.push_back(entry.path().string());
    }
  } else {
    paths.push_back(target);
  }
  return paths;
}

static void printUsage(const char* prog) {
  std::cerr
    << "Uso: " << prog << " <tempo_limite_segundos> [instancia_ou_diretorio] [arquivo_saida]\n"
    << "\n"
    << "  tempo_limite_segundos   Orçamento de tempo do ILS POR instância (ex.: 5 ou 2.5).\n"
    << "  instancia_ou_diretorio  Arquivo de instância ou diretório (padrão: instances/).\n"
    << "  arquivo_saida           CSV opcional onde os resultados também serão gravados.\n";
}

// Imprime a tabela de resultados de forma legível em qualquer stream.
static void printTable(std::ostream& os, const std::vector<Result>& results) {
  os << std::left  << std::setw(26) << "Instancia"
     << std::right << std::setw(7)  << "Itens"
     << std::setw(6)  << "Cap"
     << std::setw(6)  << "LB"
     << std::setw(6)  << "FFD"
     << std::setw(6)  << "ILS"
     << std::setw(8)  << "Gap%"
     << std::setw(10) << "Tempo(s)" << "\n";
  os << std::string(75, '-') << "\n";

  long long sumLB = 0, sumFFD = 0, sumILS = 0;
  double sumGap = 0.0, sumTime = 0.0;
  for (const Result& r : results) {
    double gap = r.lowerBound > 0
        ? 100.0 * (r.ilsBins - r.lowerBound) / r.lowerBound : 0.0;
    os << std::left  << std::setw(26) << r.filename
       << std::right << std::setw(7)  << r.numItems
       << std::setw(6)  << r.capacity
       << std::setw(6)  << r.lowerBound
       << std::setw(6)  << r.ffdBins
       << std::setw(6)  << r.ilsBins
       << std::setw(7)  << std::fixed << std::setprecision(1) << gap << "%"
       << std::setw(10) << std::fixed << std::setprecision(2) << r.seconds
       << "\n";
    sumLB += r.lowerBound;
    sumFFD += r.ffdBins;
    sumILS += r.ilsBins;
    sumGap += gap;
    sumTime += r.seconds;
  }

  if (results.size() > 1) {
    os << std::string(75, '-') << "\n";
    os << std::left << std::setw(26) << "TOTAL/MEDIA"
       << std::right << std::setw(7) << ""
       << std::setw(6) << ""
       << std::setw(6) << sumLB
       << std::setw(6) << sumFFD
       << std::setw(6) << sumILS
       << std::setw(7) << std::fixed << std::setprecision(1)
       << (sumGap / results.size()) << "%"
       << std::setw(10) << std::fixed << std::setprecision(2) << sumTime
       << "\n";
  }
}

// Grava os mesmos resultados em formato CSV.
static void writeCsv(const std::string& path, const std::vector<Result>& results) {
  std::ofstream out(path);
  if (!out.is_open()) {
    std::cerr << "AVISO: não foi possível abrir " << path << " para escrita.\n";
    return;
  }
  out << "instancia,itens,capacidade,lower_bound,ffd_bins,ils_bins,gap_percent,tempo_s\n";
  for (const Result& r : results) {
    double gap = r.lowerBound > 0
        ? 100.0 * (r.ilsBins - r.lowerBound) / r.lowerBound : 0.0;
    out << r.filename << ',' << r.numItems << ',' << r.capacity << ','
        << r.lowerBound << ',' << r.ffdBins << ',' << r.ilsBins << ','
        << std::fixed << std::setprecision(2) << gap << ','
        << std::fixed << std::setprecision(3) << r.seconds << "\n";
  }
}

int main(int argc, char** argv) {
  if (argc < 2) {
    printUsage(argv[0]);
    return 1;
  }

  double timeLimit = 0.0;
  try {
    timeLimit = std::stod(argv[1]);
  } catch (const std::exception&) {
    std::cerr << "ERRO: tempo limite inválido: " << argv[1] << "\n\n";
    printUsage(argv[0]);
    return 1;
  }
  if (timeLimit <= 0.0) {
    std::cerr << "ERRO: tempo limite deve ser positivo.\n";
    return 1;
  }

  std::string target = (argc >= 3) ? argv[2] : "instances/";
  std::string csvPath = (argc >= 4) ? argv[3] : "";

  std::vector<std::string> paths = collectInstances(target);
  std::sort(paths.begin(), paths.end());

  std::cout << "Bin Packing - ILS\n"
            << "Tempo limite por instancia: " << timeLimit << "s\n"
            << "Instancias a resolver: " << paths.size() << "\n\n";

  ILS ils;
  std::vector<Result> results;
  results.reserve(paths.size());

  for (const std::string& path : paths) {
    Instance* instance = Instance::fromFile(path);
    std::string name = fs::path(path).filename().string();

    std::cout << "Resolvendo " << name << " ... " << std::flush;

    int ffdBins = FFD::run(*instance).getNumBins();

    auto start = std::chrono::steady_clock::now();
    Solution solution = ils.run(*instance, timeLimit);
    double seconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - start).count();

    Result r{
      name,
      instance->getQntItems(),
      instance->getBinCapacity(),
      lowerBound(*instance),
      ffdBins,
      solution.getNumBins(),
      seconds
    };
    results.push_back(r);

    std::cout << r.ilsBins << " bins (LB=" << r.lowerBound << ")\n";

    delete instance;
  }

  std::cout << "\n";
  printTable(std::cout, results);

  if (!csvPath.empty()) {
    writeCsv(csvPath, results);
    std::cout << "\nResultados gravados em " << csvPath << "\n";
  }

  return 0;
}
