# M3 — Acesso concorrente a arquivos

Projeto independente em C++17 para demonstrar a condição de corrida e a exclusão mútua em `dados.txt`. No menu, use **1** para executar sem sincronização, **2** para executar com exclusão mútua, **3** para comparar, **4** para editar o valor inicial e **0** para sair.

## Executar no Ubuntu ou WSL

```bash
make
./simulador
make test
```

No CMD ou PowerShell, use:

```powershell
wsl -d Ubuntu-24.04 --cd /mnt/c/faculdade/SO/M3/parte2-acesso-concorrente -- bash -c "make && ./simulador"
```

O valor inicial padrão é 100. Pela opção **4**, você pode escolher outro inteiro para a sessão. A opção **3** grava esse mesmo valor em duas sessões isoladas de disco, uma para cada cenário. Ao reabrir o programa, o valor volta a 100. Proc1 soma 50 e Proc2 soma 30. Com o valor inicial de 100, o resultado é **130** sem sincronização e **180** com exclusão mútua.

A função `executar_etapa` em `src/concorrencia.cpp` mantém o estado de cada processo entre chamadas. Os processos usam descritores locais para abrir, ler, escrever e fechar o arquivo. O programa inclui as rotinas de disco e arquivos que reaproveita da Parte 1, e pode ser compilado sem aquela pasta.

O teste automatizado verifica descritores, permissões, transições, espera, liberação e resultados. O Valgrind registrou zero erros na suíte e no executável.
