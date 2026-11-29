#include "arquivos_abertos.h"
#include "concorrencia.h"

#include <cassert>
#include <cstring>
#include <limits>
#include <string>

namespace {
constexpr char nome[] = "dados.txt";

void iniciar(Sistema &sistema, const std::string &conteudo = "100") {
    assert(sistema_inicializar(&sistema) == SIS_OK);
    assert(sistema_criar_arquivo(&sistema, nome, TIPO_NUMERICO) == SIS_OK);
    assert(sistema_escrever_arquivo(&sistema, nome,
        reinterpret_cast<const unsigned char *>(conteudo.data()), conteudo.size()) == SIS_OK);
}

void abrir(Sistema &sistema, Processo &processo) {
    assert(fd_abrir(sistema, processo, nome, PERM_R | PERM_W, processo.fd_trabalho) == SIS_OK);
}

std::string conteudo(Sistema &sistema) {
    unsigned char bytes[MAX_CONTEUDO];
    size_t tamanho;
    assert(sistema_ler_arquivo(&sistema, nome, bytes, sizeof bytes, &tamanho) == SIS_OK);
    return {reinterpret_cast<char *>(bytes), tamanho};
}

void descritores() {
    Sistema sistema{};
    iniciar(sistema);
    Processo p1{1, "Proc1", 50}, p2{2, "Proc2", 30};
    assert(p1.pid != p2.pid);
    int fd = -1;
    assert(fd_abrir(sistema, p1, "ausente", PERM_R, fd) == SIS_NAO_ENCONTRADO && fd == -1);
    abrir(sistema, p1);
    assert(sistema_trocar_usuario(&sistema, "bruno") == SIS_OK);
    assert(fd_abrir(sistema, p2, nome, PERM_W, fd) == SIS_PERMISSAO_NEGADA && fd == -1);
    assert(fd_abrir(sistema, p2, nome, PERM_R, fd) == SIS_OK);
    assert(fd == p1.fd_trabalho);
    assert(p1.descritores[fd].arquivo == p2.descritores[fd].arquivo);
    unsigned char bytes[10] = "21";
    assert(fd_escrever(sistema, p2, fd, bytes, 2) == SIS_PERMISSAO_NEGADA);
    assert(sistema_trocar_usuario(&sistema, "ana") == SIS_OK);
    assert(sistema_excluir_arquivo(&sistema, nome) == SIS_ARQUIVO_ABERTO);
    assert(sistema_criar_pasta(&sistema, "sub") == SIS_OK);
    assert(sistema_mover_arquivo(&sistema, nome, "/sub", "movido.txt") == SIS_OK);
    assert(sistema_criar_arquivo(&sistema, nome, TIPO_NUMERICO) == SIS_OK);
    assert(sistema_trocar_usuario(&sistema, "bruno") == SIS_OK);
    assert(fd_escrever(sistema, p1, fd, bytes, 2) == SIS_OK);
    assert(fd_fechar(sistema, p1, fd) == SIS_OK);
    size_t lidos = 999;
    assert(fd_ler(sistema, p1, fd, bytes, sizeof bytes, lidos) == SIS_FD_INVALIDO && lidos == 999);
    assert(fd_escrever(sistema, p1, fd, bytes, 2) == SIS_FD_INVALIDO);
    assert(fd_fechar(sistema, p1, fd) == SIS_FD_INVALIDO);
    assert(fd_ler(sistema, p2, fd, bytes, sizeof bytes, lidos) == SIS_OK);
    assert(lidos == 2 && memcmp(bytes, "21", 2) == 0);
    assert(conteudo(sistema).empty());
    assert(sistema_entrar_pasta(&sistema, "sub") == SIS_OK);
    assert(sistema_trocar_usuario(&sistema, "ana") == SIS_OK);
    assert(sistema_alterar_permissoes(&sistema, "movido.txt", "600") == SIS_OK);
    assert(fd_ler(sistema, p2, fd, bytes, sizeof bytes, lidos) == SIS_PERMISSAO_NEGADA);
    assert(fd_fechar(sistema, p2, fd) == SIS_OK);
    assert(sistema_excluir_arquivo(&sistema, "movido.txt") == SIS_OK);
    sistema_liberar(&sistema);
}

void sessoes() {
    Sistema sistema{}, outro{};
    iniciar(sistema);
    iniciar(outro);
    Processo processo{1, "Proc1", 10};
    abrir(sistema, processo);
    const int fd = processo.fd_trabalho;
    unsigned char bytes[10];
    size_t lidos;
    assert(fd_ler(outro, processo, fd, bytes, sizeof bytes, lidos) == SIS_FD_INVALIDO);
    sistema_liberar(&sistema);
    iniciar(sistema);
    assert(fd_ler(sistema, processo, fd, bytes, sizeof bytes, lidos) == SIS_FD_INVALIDO);
    abrir(sistema, processo);
    assert(processo.fd_trabalho == fd);
    for (int i = 1; i < MAX_DESCRITORES; ++i) {
        int extra = -1;
        assert(fd_abrir(sistema, processo, nome, PERM_R, extra) == SIS_OK && extra == i);
    }
    int extra = -1;
    assert(fd_abrir(sistema, processo, nome, PERM_R, extra) == SIS_TABELA_FDS_CHEIA);
    for (int i = 0; i < MAX_DESCRITORES; ++i) {
        assert(fd_fechar(sistema, processo, i) == SIS_OK);
    }
    sistema_liberar(&outro);
    sistema_liberar(&sistema);
}

void etapas(int incremento1, int incremento2, bool ordem_invertida) {
    Sistema sistema{};
    iniciar(sistema);
    Processo p1{1, "Proc1", incremento1}, p2{2, "Proc2", incremento2};
    Processo &primeiro = ordem_invertida ? p2 : p1;
    Processo &segundo = ordem_invertida ? p1 : p2;
    abrir(sistema, primeiro);
    abrir(sistema, segundo);
    const Arquivo *arquivo = primeiro.descritores[primeiro.fd_trabalho].arquivo;
    assert(executar_etapa(sistema, primeiro, true).estado == EstadoEtapa::avancou);
    assert(primeiro.valor_local == 100 && primeiro.etapa == Etapa::atualizacao);
    assert(arquivo->pid_bloqueio == primeiro.pid);
    assert(executar_etapa(sistema, segundo, true).estado == EstadoEtapa::aguardando);
    assert(segundo.valor_local == 0 && segundo.etapa == Etapa::leitura);
    const unsigned char bytes[] = "0";
    assert(fd_escrever(sistema, segundo, segundo.fd_trabalho, bytes, 1) == SIS_ARQUIVO_BLOQUEADO);
    assert(executar_etapa(sistema, primeiro, true).estado == EstadoEtapa::avancou);
    assert(primeiro.valor_local == 100 + primeiro.incremento && primeiro.etapa == Etapa::escrita);
    assert(conteudo(sistema) == "100");
    assert(executar_etapa(sistema, primeiro, true).estado == EstadoEtapa::avancou);
    assert(primeiro.etapa == Etapa::finalizacao && arquivo->pid_bloqueio == primeiro.pid);
    assert(conteudo(sistema) == std::to_string(primeiro.valor_local));
    assert(executar_etapa(sistema, primeiro, true).estado == EstadoEtapa::concluido);
    assert(primeiro.etapa == Etapa::finalizado && arquivo->pid_bloqueio == 0);
    assert(primeiro.fd_trabalho == -1 && arquivo->descritores_abertos == 1);
    assert(executar_etapa(sistema, segundo, true).estado == EstadoEtapa::avancou);
    assert(segundo.valor_local == primeiro.valor_local);
    assert(executar_etapa(sistema, segundo, true).estado == EstadoEtapa::avancou);
    assert(executar_etapa(sistema, segundo, true).estado == EstadoEtapa::avancou);
    assert(executar_etapa(sistema, segundo, true).estado == EstadoEtapa::concluido);
    assert(executar_etapa(sistema, primeiro, true).estado == EstadoEtapa::concluido);
    assert(conteudo(sistema) == std::to_string(100 + incremento1 + incremento2));
    assert(arquivo->descritores_abertos == 0 && arquivo->pid_bloqueio == 0);
    sistema_liberar(&sistema);
}

void falha_libera_bloqueio(const std::string &texto, bool falha_na_atualizacao) {
    Sistema sistema{};
    iniciar(sistema, texto);
    Processo processo{1, "Proc1", 1};
    abrir(sistema, processo);
    const Arquivo *arquivo = processo.descritores[processo.fd_trabalho].arquivo;
    if (falha_na_atualizacao) {
        assert(executar_etapa(sistema, processo, true).estado == EstadoEtapa::avancou);
        assert(arquivo->pid_bloqueio == 1);
    }
    const ResultadoEtapa resultado = executar_etapa(sistema, processo, true);
    assert(resultado.estado == EstadoEtapa::falhou && resultado.erro == SIS_ARGUMENTO_INVALIDO);
    assert(processo.etapa == Etapa::erro && processo.fd_trabalho == -1);
    assert(arquivo->pid_bloqueio == 0 && arquivo->descritores_abertos == 0);
    assert(conteudo(sistema) == texto);
    sistema_liberar(&sistema);
}

void cenarios() {
    FILE *saida = tmpfile();
    assert(saida);
    for (int repeticao = 0; repeticao < 2; ++repeticao) {
        int valor;
        assert(demonstrar_concorrencia(false, saida, valor) == SIS_OK && valor == 130);
        assert(demonstrar_concorrencia(true, saida, valor) == SIS_OK && valor == 180);
    }
    fclose(saida);
}
}

int main() {
    descritores();
    sessoes();
    etapas(50, 30, false);
    etapas(50, 30, true);
    etapas(7, -3, true);
    falha_libera_bloqueio("12x", false);
    falha_libera_bloqueio("99999999999999999999", false);
    falha_libera_bloqueio(std::to_string(std::numeric_limits<int>::max()), true);
    cenarios();
    puts("Descritores, etapas, bloqueio e cenarios M3 aprovados.");
}
