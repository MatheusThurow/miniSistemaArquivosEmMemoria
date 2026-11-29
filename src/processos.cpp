#include "processos.h"

Processo::Processo(unsigned int pid, const char *nome, int incremento)
    : pid(pid), nome(nome), incremento(incremento) {}
