#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using Clock = std::chrono::steady_clock;

struct ResultadoOrdenacao {
    long long operacoes = 0;
};

struct RegistroTeste {
    std::string algoritmo;
    std::string complexidade_media;
    std::string complexidade_pior;
    int tamanho = 0;
    std::vector<double> tempos;
    double media = 0.0;
    double desvio = 0.0;
    long long operacoes = 0;
};

using FuncaoOrdenacao = ResultadoOrdenacao (*)(std::vector<int>&);

std::vector<int> gerar_vetor(int tamanho, unsigned int semente) {
    std::mt19937 gerador(semente);
    std::uniform_int_distribution<int> numero(0, 1'000'000);

    std::vector<int> valores(tamanho);
    for (int& valor : valores) {
        valor = numero(gerador);
    }
    return valores;
}

ResultadoOrdenacao selection_sort(std::vector<int>& valores) {
    ResultadoOrdenacao resultado;
    const int n = static_cast<int>(valores.size());

    for (int i = 0; i < n - 1; ++i) {
        int menor = i;

        for (int j = i + 1; j < n; ++j) {
            if (valores[j] < valores[menor]) {
                menor = j;
            }
        }

        if (menor != i) {
            std::swap(valores[i], valores[menor]);
            ++resultado.operacoes;
        }
    }

    return resultado;
}

void merge_sort_rec(std::vector<int>& valores, std::vector<int>& auxiliar, int inicio, int fim, long long& movimentos) {
    if (fim - inicio <= 1) {
        return;
    }

    const int meio = inicio + (fim - inicio) / 2;
    merge_sort_rec(valores, auxiliar, inicio, meio, movimentos);
    merge_sort_rec(valores, auxiliar, meio, fim, movimentos);

    int i = inicio;
    int j = meio;
    int k = inicio;

    while (i < meio && j < fim) {
        if (valores[i] <= valores[j]) {
            auxiliar[k++] = valores[i++];
        } else {
            auxiliar[k++] = valores[j++];
        }
    }

    while (i < meio) {
        auxiliar[k++] = valores[i++];
    }

    while (j < fim) {
        auxiliar[k++] = valores[j++];
    }

    for (int pos = inicio; pos < fim; ++pos) {
        valores[pos] = auxiliar[pos];
        ++movimentos;
    }
}

ResultadoOrdenacao merge_sort(std::vector<int>& valores) {
    ResultadoOrdenacao resultado;
    std::vector<int> auxiliar(valores.size());

    merge_sort_rec(valores, auxiliar, 0, static_cast<int>(valores.size()), resultado.operacoes);
    return resultado;
}

void quick_sort_rec(std::vector<int>& valores, int esquerda, int direita, long long& trocas) {
    int i = esquerda;
    int j = direita;
    const int pivo = valores[esquerda + (direita - esquerda) / 2];

    while (i <= j) {
        while (valores[i] < pivo) {
            ++i;
        }

        while (valores[j] > pivo) {
            --j;
        }

        if (i <= j) {
            if (i < j) {
                std::swap(valores[i], valores[j]);
                ++trocas;
            }
            ++i;
            --j;
        }
    }

    if (esquerda < j) {
        quick_sort_rec(valores, esquerda, j, trocas);
    }

    if (i < direita) {
        quick_sort_rec(valores, i, direita, trocas);
    }
}

ResultadoOrdenacao quick_sort(std::vector<int>& valores) {
    ResultadoOrdenacao resultado;

    if (!valores.empty()) {
        quick_sort_rec(valores, 0, static_cast<int>(valores.size()) - 1, resultado.operacoes);
    }

    return resultado;
}

double calcular_media(const std::vector<double>& valores) {
    return std::accumulate(valores.begin(), valores.end(), 0.0) / static_cast<double>(valores.size());
}

double calcular_desvio(const std::vector<double>& valores, double media) {
    if (valores.size() < 2) {
        return 0.0;
    }

    double soma = 0.0;
    for (double valor : valores) {
        const double diferenca = valor - media;
        soma += diferenca * diferenca;
    }

    return std::sqrt(soma / static_cast<double>(valores.size() - 1));
}

RegistroTeste executar_teste(
    const std::string& algoritmo,
    const std::string& complexidade_media,
    const std::string& complexidade_pior,
    const std::vector<int>& original,
    FuncaoOrdenacao ordenar
) {
    RegistroTeste registro;
    registro.algoritmo = algoritmo;
    registro.complexidade_media = complexidade_media;
    registro.complexidade_pior = complexidade_pior;
    registro.tamanho = static_cast<int>(original.size());

    for (int execucao = 0; execucao < 3; ++execucao) {
        std::vector<int> copia = original;

        const auto inicio = Clock::now();
        ResultadoOrdenacao resultado = ordenar(copia);
        const auto fim = Clock::now();

        if (!std::is_sorted(copia.begin(), copia.end())) {
            throw std::runtime_error("Falha na ordenacao: " + algoritmo);
        }

        const std::chrono::duration<double> duracao = fim - inicio;
        registro.tempos.push_back(duracao.count());
        registro.operacoes = resultado.operacoes;
    }

    registro.media = calcular_media(registro.tempos);
    registro.desvio = calcular_desvio(registro.tempos, registro.media);
    return registro;
}

void imprimir_linha_csv(const RegistroTeste& registro) {
    std::cout
        << '"' << registro.algoritmo << '"' << ','
        << '"' << registro.complexidade_media << '"' << ','
        << '"' << registro.complexidade_pior << '"' << ','
        << registro.tamanho << ','
        << std::fixed << std::setprecision(9)
        << registro.tempos[0] << ','
        << registro.tempos[1] << ','
        << registro.tempos[2] << ','
        << registro.media << ','
        << registro.desvio << ','
        << registro.operacoes
        << '\n';
}

int main() {
    const std::vector<int> tamanhos = {1'000, 10'000, 100'000};

    std::cout
        << "algoritmo,complexidade_media,complexidade_pior,tamanho,"
        << "execucao_1_s,execucao_2_s,execucao_3_s,tempo_medio_s,desvio_padrao_s,operacoes\n";

    for (int tamanho : tamanhos) {
        const std::vector<int> original = gerar_vetor(tamanho, 20260605u + static_cast<unsigned int>(tamanho));

        imprimir_linha_csv(executar_teste("Selection Sort", "O(n^2)", "O(n^2)", original, selection_sort));
        imprimir_linha_csv(executar_teste("Merge Sort", "O(n log n)", "O(n log n)", original, merge_sort));
        imprimir_linha_csv(executar_teste("Quick Sort", "O(n log n)", "O(n^2)", original, quick_sort));
    }

    return 0;
}
