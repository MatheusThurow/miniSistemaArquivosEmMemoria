#include "concorrencia.h"
#include "arquivos_abertos.h"
#include <charconv>
#include <limits>

static Resultado interpretar_inteiro(const unsigned char *bytes, size_t lidos, int &valor) {
    const char *inicio = reinterpret_cast<const char *>(bytes);
    const char *fim = inicio + lidos;
    int numero;
    auto conversao = std::from_chars(inicio, fim, numero);
    if (conversao.ec != std::errc{} || conversao.ptr != fim) {
        return SIS_ARGUMENTO_INVALIDO;
    }
    valor = numero;
    return SIS_OK;
}

static Resultado ler_inteiro(Sistema &sistema, const Processo &processo, int fd, int &valor) {
    unsigned char bytes[MAX_CONTEUDO];
    size_t lidos;
    Resultado resultado = fd_ler(sistema, processo, fd, bytes, sizeof bytes, lidos);
    return resultado == SIS_OK ? interpretar_inteiro(bytes, lidos, valor) : resultado;
}

static Resultado escrever_inteiro(Sistema &sistema, const Processo &processo, int fd, int valor) {
    char bytes[std::numeric_limits<int>::digits10 + 3];
    auto conversao = std::to_chars(bytes, bytes + sizeof bytes, valor);
    return fd_escrever(sistema, processo, fd, reinterpret_cast<const unsigned char *>(bytes),
                       static_cast<size_t>(conversao.ptr - bytes));
}

ResultadoEtapa executar_etapa(Sistema &sistema, Processo &processo, bool sincronizado) {
    const int fd = processo.fd_trabalho;
    Resultado resultado = SIS_OK;

    switch (processo.etapa) {
    case Etapa::leitura:
        if (sincronizado) {
            resultado = fd_bloquear(sistema, processo, fd);
        }
        if (resultado == SIS_OK) {
            resultado = ler_inteiro(sistema, processo, fd, processo.valor_local);
        }
        if (resultado == SIS_OK) {
            processo.etapa = Etapa::atualizacao;
        }
        break;

    case Etapa::atualizacao: {
        const long long soma = static_cast<long long>(processo.valor_local) + processo.incremento;
        if (soma < std::numeric_limits<int>::min() || soma > std::numeric_limits<int>::max()) {
            resultado = SIS_ARGUMENTO_INVALIDO;
        } else {
            processo.valor_local = static_cast<int>(soma);
            processo.etapa = Etapa::escrita;
        }
        break;
    }

    case Etapa::escrita:
        resultado = escrever_inteiro(sistema, processo, fd, processo.valor_local);
        if (resultado == SIS_OK) {
            processo.etapa = Etapa::finalizacao;
        }
        break;

    case Etapa::finalizacao:
        resultado = fd_fechar(sistema, processo, fd);
        if (resultado == SIS_OK) {
            processo.fd_trabalho = -1;
            processo.etapa = Etapa::finalizado;
            return {EstadoEtapa::concluido};
        }
        break;

    case Etapa::finalizado:
        return {EstadoEtapa::concluido};

    case Etapa::erro:
        return {EstadoEtapa::falhou, SIS_SEM_ALTERACAO};
    }

    if (resultado == SIS_ARQUIVO_BLOQUEADO) {
        return {EstadoEtapa::aguardando};
    }
    if (resultado != SIS_OK) {
        fd_fechar(sistema, processo, fd);
        processo.fd_trabalho = -1;
        processo.etapa = Etapa::erro;
        return {EstadoEtapa::falhou, resultado};
    }
    return {EstadoEtapa::avancou};
}

static Resultado executar_cenario(Sistema &sistema, bool sincronizado, FILE *saida,
                                   int &valor_final, int valor_inicial) {
    constexpr char nome[] = "dados.txt";
    Processo proc1{1, "Proc1", INCREMENTO_PROC1};
    Processo proc2{2, "Proc2", INCREMENTO_PROC2};
    Resultado resultado = sistema_criar_arquivo(&sistema, nome, TIPO_NUMERICO);
    if (resultado != SIS_OK) {
        return resultado;
    }
    char inicial[std::numeric_limits<int>::digits10 + 3];
    auto conversao = std::to_chars(inicial, inicial + sizeof inicial, valor_inicial);
    resultado = sistema_escrever_arquivo(&sistema, nome,
        reinterpret_cast<const unsigned char *>(inicial),
        static_cast<size_t>(conversao.ptr - inicial));
    if (resultado != SIS_OK) {
        return resultado;
    }

    Processo *processos[] = {&proc1, &proc2};
    const Arquivo *arquivo;
    resultado = sistema_consultar_arquivo(&sistema, nome, &arquivo);
    if (resultado != SIS_OK) {
        return resultado;
    }
    fprintf(saida, "\n%s | %s = %d | FCB ID = %llu\n",
            sincronizado ? "Com exclusao mutua" : "Sem sincronizacao", nome, valor_inicial,
            static_cast<unsigned long long>(arquivo->id));
    for (Processo *processo : processos) {
        resultado = fd_abrir(sistema, *processo, nome, PERM_R | PERM_W, processo->fd_trabalho);
        if (resultado != SIS_OK) {
            return resultado;
        }
        fprintf(saida, "%s PID=%u FD=%d abre %s (incremento %+d)\n",
                processo->nome, processo->pid, processo->fd_trabalho, nome, processo->incremento);
    }

    constexpr int sem_bloqueio[] = {0, 1, 0, 1, 0, 1, 0, 1};
    constexpr int com_bloqueio[] = {0, 1, 0, 0, 0, 1, 1, 1, 1};
    const int *ordem = sincronizado ? com_bloqueio : sem_bloqueio;
    const size_t passos = sincronizado ? sizeof com_bloqueio / sizeof *com_bloqueio
                                      : sizeof sem_bloqueio / sizeof *sem_bloqueio;
    const char *etapas[] = {"leitura", "atualizacao", "escrita", "finalizacao", "finalizado", "erro"};
    for (size_t passo = 0; passo < passos; ++passo) {
        Processo &processo = *processos[ordem[passo]];
        const int fd = processo.fd_trabalho;
        const Etapa etapa = processo.etapa;
        const unsigned int dono_anterior = arquivo->pid_bloqueio;
        ResultadoEtapa execucao = executar_etapa(sistema, processo, sincronizado);
        if (execucao.estado == EstadoEtapa::falhou) {
            return execucao.erro;
        }
        unsigned char bytes[MAX_CONTEUDO];
        size_t lidos;
        resultado = disco_ler(&sistema.disco, arquivo, bytes, sizeof bytes, &lidos);
        if (resultado != SIS_OK) {
            return resultado;
        }
        fprintf(saida, "%zu. %s PID=%u FD=%d | %s | local=", passo + 1, processo.nome,
                processo.pid, fd, etapas[static_cast<size_t>(etapa)]);
        if (execucao.estado == EstadoEtapa::aguardando) {
            fputs("- (aguardando)", saida);
        } else {
            fprintf(saida, "%d", processo.valor_local);
        }
        fprintf(saida, " | arquivo=%.*s | bloqueio=", static_cast<int>(lidos),
                reinterpret_cast<const char *>(bytes));
        if (arquivo->pid_bloqueio) {
            fprintf(saida, "PID %u%s\n", arquivo->pid_bloqueio,
                    dono_anterior ? "" : " adquiriu");
        } else {
            fprintf(saida, "livre%s\n", dono_anterior ? " (liberado)" : "");
        }
    }

    unsigned char bytes[MAX_CONTEUDO];
    size_t lidos;
    resultado = sistema_ler_arquivo(&sistema, nome, bytes, sizeof bytes, &lidos);
    if (resultado != SIS_OK) {
        return resultado;
    }
    resultado = interpretar_inteiro(bytes, lidos, valor_final);
    if (resultado != SIS_OK) {
        return resultado;
    }
    const int soma = valor_inicial + proc1.incremento + proc2.incremento;
    const int esperado = sincronizado ? soma : valor_inicial + proc2.incremento;
    fprintf(saida, "Esperado no cenario=%d | obtido=%d | soma dos incrementos=%d | %s\n",
            esperado, valor_final, soma,
            valor_final == soma ? "consistente" : "atualizacao perdida");
    return SIS_OK;
}

Resultado demonstrar_concorrencia(bool sincronizado, FILE *saida, int &valor_final,
                                   int valor_inicial) {
    if (!saida || valor_inicial > std::numeric_limits<int>::max() - INCREMENTO_PROC1 - INCREMENTO_PROC2) {
        return SIS_ARGUMENTO_INVALIDO;
    }
    Sistema sistema{};
    Resultado resultado = sistema_inicializar(&sistema);
    if (resultado == SIS_OK) {
        resultado = executar_cenario(sistema, sincronizado, saida, valor_final, valor_inicial);
    }
    sistema_liberar(&sistema);
    return resultado;
}
