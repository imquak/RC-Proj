NetBoX - Projeto de Redes de Computadores 2026/2027
Grupo 67

Compilar
--------
Basta correr "make" na pasta do projeto. Fica criado o executável "user"
na mesma pasta. "make clean" apaga os .o e o executável.

Correr
------
     ./user -m peerport [-n DSIP] [-p DSport]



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


Funcionamento do get e do servidor P2P
--------------------------------------
O comando "get" usa a lista de peers devolvida pelo último "versions"
para esse ficheiro.
Para cada peer marcado como AVL, confirma a
disponibilidade e o IP/port atuais com WHR e tenta transferir via GET.
Se um peer falhar ou responder RGT NOK, passa ao seguinte.
O ficheiro é guardado primeiro em ".<filename>.part" e só é renomeado
para "<filename>" depois de todos os bytes chegarem, para evitar ficheiros
corrompidos se a ligação falhar a meio.

Outras notas
------------
Os pedidos UDP têm timeout de 3 segundos e são repetidos até 3 vezes. Se
o DS não responder, aparece uma mensagem e o programa continua.
Erros de rede não fecham o programa: só termina com "exit" (ou com EOF
no stdin).
O exit não deixa sair se ainda houver alguém com login feito.


Ficheiros
---------
    main.c          argumentos, ciclo com select(), leitura de comandos
    commands.c/.h   comandos do utilizador (UDP e TCP com o DS, get)
    peer.c/.h       servidor TCP de peers e download de ficheiros
    net.c/.h        funções auxiliares de sockets (UDP com timeout, read/write)
    validators.c/.h validação de UID, password, filename, label, porto, IP
    common.h        includes, constantes e variáveis globais
    Makefile 