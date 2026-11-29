#ifndef ARQUIVOS_ABERTOS_H
#define ARQUIVOS_ABERTOS_H

#include "processos.h"

// FDs sao locais ao processo. Os modos aceitos sao R, W ou R|W.
Resultado fd_abrir(Sistema &sistema, Processo &processo, const char *nome,
                    unsigned int modo, int &fd);
Resultado fd_fechar(Sistema &sistema, Processo &processo, int fd);
Resultado fd_ler(Sistema &sistema, const Processo &processo, int fd,
                  unsigned char *saida, size_t capacidade, size_t &lido);
Resultado fd_escrever(Sistema &sistema, const Processo &processo, int fd,
                       const unsigned char *conteudo, size_t tamanho);
Resultado fd_bloquear(Sistema &sistema, const Processo &processo, int fd);

#endif
