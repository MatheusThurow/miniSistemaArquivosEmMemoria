#ifndef PROCESSOS_H
#define PROCESSOS_H

#include "sistema.h"

enum class Etapa { leitura, atualizacao, escrita, finalizacao, finalizado, erro };

struct Descritor {
    Sistema *sistema{};
    uint64_t sessao{};
    Arquivo *arquivo{};
    Usuario usuario{};
    unsigned int modo{};
};

constexpr int MAX_DESCRITORES = 16;

struct Processo {
    Processo(unsigned int pid, const char *nome, int incremento);
    Processo(const Processo &) = delete;
    Processo &operator=(const Processo &) = delete;

    const unsigned int pid;
    const char *const nome;
    const int incremento;
    int valor_local{};
    Etapa etapa{Etapa::leitura};
    int fd_trabalho{-1};
    Descritor descritores[MAX_DESCRITORES]{};
};

#endif
