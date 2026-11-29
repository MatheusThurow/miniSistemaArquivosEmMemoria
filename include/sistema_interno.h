#ifndef SISTEMA_INTERNO_H
#define SISTEMA_INTERNO_H

#include "sistema.h"

// funcoes auxiliares compartilhadas entre os modulos; o menu usa sistemah
void *criar_vetor_maior(const void *antigo, size_t quantidade, size_t capacidade,
                        size_t tamanho_item, size_t *nova_capacidade);
bool sistema_esta_pronto(const Sistema *sistema);
const Usuario *obter_usuario_atual(const Sistema *sistema);
Arquivo *buscar_arquivo(const Diretorio *diretorio, const char *nome);
Diretorio *buscar_pasta(const Diretorio *diretorio, const char *nome);
bool nome_ja_existe(const Diretorio *diretorio, const char *nome);
Resultado obter_arquivo_atual(Sistema *sistema, const char *nome, Arquivo **arquivo);

Resultado ler_conteudo(Sistema *sistema, Arquivo *arquivo, unsigned char *saida,
                        size_t capacidade, size_t *lido);
Resultado escrever_conteudo(Sistema *sistema, Arquivo *arquivo,
                             const unsigned char *conteudo, size_t tamanho);

#endif
