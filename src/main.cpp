#include "concorrencia.h"

#include <charconv>
#include <cstdlib>
#include <limits>
#include <iostream>
#include <string>

int main() {
    int valor_inicial = 100;
    std::string opcao;
    while (true) {
        std::cout << "\nM3 - Acesso concorrente\n"
                  << "Valor inicial de dados.txt: " << valor_inicial << "\n"
                  << "1. Sem sincronizacao\n"
                     "2. Com exclusao mutua\n"
                     "3. Comparar os dois cenarios\n"
                     "4. Editar valor inicial de dados.txt\n"
                     "0. Sair\n"
                     "Opcao: " << std::flush;
        if (!std::getline(std::cin, opcao) || opcao == "0") {
            return EXIT_SUCCESS;
        }

        if (opcao == "4") {
            std::cout << "Novo valor inteiro: " << std::flush;
            std::string entrada;
            if (!std::getline(std::cin, entrada)) {
                return EXIT_SUCCESS;
            }
            int novo;
            const char *fim = entrada.data() + entrada.size();
            auto conversao = std::from_chars(entrada.data(), fim, novo);
            constexpr int maximo = std::numeric_limits<int>::max()
                                 - INCREMENTO_PROC1 - INCREMENTO_PROC2;
            if (conversao.ec != std::errc{} || conversao.ptr != fim || novo > maximo) {
                std::cout << "Digite um inteiro entre " << std::numeric_limits<int>::min()
                          << " e " << maximo << ".\n";
            } else {
                valor_inicial = novo;
            }
            continue;
        }

        int sem_bloqueio, com_bloqueio;
        Resultado resultado = SIS_OK;
        if (opcao == "1") {
            resultado = demonstrar_concorrencia(false, stdout, sem_bloqueio, valor_inicial);
        } else if (opcao == "2") {
            resultado = demonstrar_concorrencia(true, stdout, com_bloqueio, valor_inicial);
        } else if (opcao == "3") {
            resultado = demonstrar_concorrencia(false, stdout, sem_bloqueio, valor_inicial);
            if (resultado == SIS_OK) {
                resultado = demonstrar_concorrencia(true, stdout, com_bloqueio, valor_inicial);
            }
            if (resultado == SIS_OK) {
                printf("Comparacao: sem sincronizacao = %d | com exclusao mutua = %d\n",
                       sem_bloqueio, com_bloqueio);
            }
        } else {
            puts("Opcao invalida.");
        }
        if (resultado != SIS_OK) {
            fprintf(stderr, "%s\n", resultado_mensagem(resultado));
        }
    }
}
