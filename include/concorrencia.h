#ifndef CONCORRENCIA_H
#define CONCORRENCIA_H

#include "processos.h"
#include <cstdio>

enum class EstadoEtapa { avancou, aguardando, concluido, falhou };
struct ResultadoEtapa {
    EstadoEtapa estado;
    Resultado erro{SIS_OK};
};

ResultadoEtapa executar_etapa(Sistema &sistema, Processo &processo, bool sincronizado);
constexpr int INCREMENTO_PROC1 = 50;
constexpr int INCREMENTO_PROC2 = 30;

Resultado demonstrar_concorrencia(bool sincronizado, FILE *saida, int &valor_final,
                                   int valor_inicial = 100);

#endif
