NetBoX - Projeto de Redes de Computadores 2026/2027
Grupo 67

Compilar
--------
Basta correr "make" na pasta do projeto. Fica criado o executável "user"
na mesma pasta. "make clean" apaga os .o e o executável.

Correr
------
     ./user -m peerport [-n DSIP] [-p DSport]


Também pusemos uma opção -d, que não vem no enunciado, para ver as
mensagens que são enviadas e recebidas. Usamos para fazer debug.

Comandos
--------
    login UID password
    logout
    unregister
    exit
    publish filename label
    remove filename
    list
    versions filename
    get filename


Como funciona o get
-------------------
O get vai buscar os peers que apareceram no último "versions" desse
ficheiro. Se ainda não tivermos feito versions para esse ficheiro, pede a
lista ao DS sozinho. Depois, para cada peer que esteja AVL, faz um WHR para
confirmar que ainda está disponível e saber o IP e o
port, liga-se por TCP e manda o GET. Se esse peer falhar, tenta o seguinte.

O ficheiro é primeiro escrito num temporário e só é renomeado
quando chega tudo. Assim, se a ligação falhar durante o processo, não fica um ficheiro
cortado com o nome correto. O ficheiro recebido fica na pasta de onde se
correu o ./user e se já existir um com o mesmo nome é substituído.


Outras notas
------------
- Os pedidos UDP têm timeout de 3 segundos e são repetidos até 3 vezes. Se
  o DS não responder, aparece uma mensagem e o programa continua.
- Erros de rede não fecham o programa: só termina com "exit".
- O exit não deixa sair se ainda houver alguém com login feito.


Ficheiros
---------
    main.c          argumentos, ciclo com select(), leitura de comandos
    commands.c/.h   comandos do utilizador (UDP e TCP com o DS, get)
    peer.c/.h       servidor TCP de peers e download de ficheiros
    net.c/.h        funções auxiliares de sockets (UDP com timeout, read/write)
    validators.c/.h validação de UID, password, filename, label, porto, IP
    common.h        includes, constantes e variáveis globais
    Makefile
