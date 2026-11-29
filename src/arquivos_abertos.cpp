#include "arquivos_abertos.h"
#include "sistema_interno.h"

static bool sessao_ativa(const Descritor &descritor) {
    return descritor.sistema && descritor.sessao == descritor.sistema->sessao;
}

static const Descritor *obter_descritor(Sistema &sistema, const Processo &processo, int fd) {
    if (fd < 0 || fd >= MAX_DESCRITORES) {
        return nullptr;
    }
    const Descritor &descritor = processo.descritores[fd];
    return descritor.sistema == &sistema && sessao_ativa(descritor) ? &descritor : nullptr;
}

Resultado fd_abrir(Sistema &sistema, Processo &processo, const char *nome,
                    unsigned int modo, int &fd) {
    if (!processo.pid || !modo || (modo & ~(PERM_R | PERM_W))) {
        return SIS_ARGUMENTO_INVALIDO;
    }
    Arquivo *arquivo;
    Resultado resultado = obter_arquivo_atual(&sistema, nome, &arquivo);
    if (resultado != SIS_OK) {
        return resultado;
    }
    const Usuario *usuario = obter_usuario_atual(&sistema);
    if (!arquivo_tem_permissao(arquivo, usuario, modo)) {
        return SIS_PERMISSAO_NEGADA;
    }
    for (int indice = 0; indice < MAX_DESCRITORES; ++indice) {
        Descritor &descritor = processo.descritores[indice];
        if (!descritor.sistema || (descritor.sistema == &sistema && !sessao_ativa(descritor))) {
            descritor = {&sistema, sistema.sessao, arquivo, *usuario, modo};
            ++arquivo->descritores_abertos;
            fd = indice;
            return SIS_OK;
        }
    }
    return SIS_TABELA_FDS_CHEIA;
}

Resultado fd_fechar(Sistema &sistema, Processo &processo, int fd) {
    const Descritor *descritor = obter_descritor(sistema, processo, fd);
    if (!descritor) {
        return SIS_FD_INVALIDO;
    }
    Arquivo *arquivo = descritor->arquivo;
    if (arquivo->pid_bloqueio == processo.pid && arquivo->fd_bloqueio == fd) {
        arquivo->pid_bloqueio = 0;
        arquivo->fd_bloqueio = 0;
    }
    --arquivo->descritores_abertos;
    processo.descritores[fd] = {};
    return SIS_OK;
}

static Resultado verificar_acesso(const Descritor *descritor, unsigned int pid,
                                   unsigned int modo) {
    if (!descritor) {
        return SIS_FD_INVALIDO;
    }
    if ((descritor->modo & modo) != modo ||
        !arquivo_tem_permissao(descritor->arquivo, &descritor->usuario, modo)) {
        return SIS_PERMISSAO_NEGADA;
    }
    const unsigned int proprietario = descritor->arquivo->pid_bloqueio;
    return proprietario && proprietario != pid ? SIS_ARQUIVO_BLOQUEADO : SIS_OK;
}

Resultado fd_ler(Sistema &sistema, const Processo &processo, int fd,
                  unsigned char *saida, size_t capacidade, size_t &lido) {
    const Descritor *descritor = obter_descritor(sistema, processo, fd);
    Resultado resultado = verificar_acesso(descritor, processo.pid, PERM_R);
    return resultado == SIS_OK
        ? ler_conteudo(&sistema, descritor->arquivo, saida, capacidade, &lido) : resultado;
}

Resultado fd_escrever(Sistema &sistema, const Processo &processo, int fd,
                       const unsigned char *conteudo, size_t tamanho) {
    const Descritor *descritor = obter_descritor(sistema, processo, fd);
    Resultado resultado = verificar_acesso(descritor, processo.pid, PERM_W);
    return resultado == SIS_OK
        ? escrever_conteudo(&sistema, descritor->arquivo, conteudo, tamanho) : resultado;
}

Resultado fd_bloquear(Sistema &sistema, const Processo &processo, int fd) {
    const Descritor *descritor = obter_descritor(sistema, processo, fd);
    Resultado resultado = verificar_acesso(descritor, processo.pid, PERM_R | PERM_W);
    if (resultado != SIS_OK) {
        return resultado;
    }
    Arquivo *arquivo = descritor->arquivo;
    if (!arquivo->pid_bloqueio) {
        arquivo->pid_bloqueio = processo.pid;
        arquivo->fd_bloqueio = fd;
    }
    return SIS_OK;
}
