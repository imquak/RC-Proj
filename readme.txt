NetBoX - Projeto de Redes de Computadores 2026/2027
Grupo 67

Compilar
--------
Basta correr "make" na pasta do projeto. Fica criado o executável "user"
na mesma pasta. "make clean" apaga os .o e o executável.

Compila sem avisos em Ubuntu com gcc (-Wall -Wextra).

Correr
------
    ./user -m peerport [-n DSIP] [-p DSport]

O -m é obrigatório (é o porto TCP onde ficamos à escuta de pedidos de
outros utilizadores). Se não passarmos -n e -p usa o DS dos professores
(193.136.138.142, porto 59000).

Também pusemos uma opção -d, que não vem no enunciado, para ver as
mensagens que são enviadas e recebidas. Deu-nos jeito para fazer debug e
deixámos ficar.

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
    where filename UID
    get filename

O "where" aparece na secção 2 do enunciado mas não na lista de comandos da
3.1, por isso implementámo-lo como comando à parte. O "get" também usa o
WHR internamente.

Como funciona o get
-------------------
O get vai buscar os peers que apareceram no último "versions" desse
ficheiro. Se ainda não tivermos feito versions para esse ficheiro, pede a
lista ao DS sozinho. Depois, para cada peer que esteja AVL (e que não sejamos
nós), faz um WHR para confirmar que ainda está disponível e saber o IP e o
porto, liga-se por TCP e manda o GET. Se esse peer falhar, tenta o seguinte.

O ficheiro é primeiro escrito num temporário (.nome.part) e só é renomeado
quando chega tudo. Assim, se a ligação cair a meio, não fica um ficheiro
cortado com o nome certo. O ficheiro recebido fica na pasta de onde se
correu o ./user e, se já existir um com o mesmo nome, é substituído.

Do lado de quem envia, servimos qualquer ficheiro da pasta atual que tenha
um nome válido, mesmo que não tenha sido publicado. Como o nome não pode ter
'/', não dá para pedir ficheiros de fora da pasta.

Concorrência
------------
No ciclo principal usamos select() sobre o stdin e o socket de escuta TCP,
para conseguir receber comandos e pedidos de outros peers ao mesmo tempo.
Cada pedido GET que chega é atendido num processo filho (fork). Assim, enviar
um ficheiro grande não bloqueia a interface.

Para o select funcionar bem lemos o stdin com read() em vez de fgets(). Com
fgets, se se colassem vários comandos de uma vez, alguns ficavam no buffer
do stdio e o select não os via.

Outras notas
------------
- Os pedidos UDP têm timeout de 3 segundos e são repetidos até 3 vezes. Se
  o DS não responder, aparece uma mensagem e o programa continua.
- As leituras e escritas TCP tratam os casos em que o read()/write()
  devolvem menos bytes do que os pedidos.
- Erros de rede não fecham o programa: só termina com "exit" (ou com EOF
  no stdin).
- No versions, a hora de publicação é tudo o que está entre o label e o
  AVL/NAV. Fizemos assim para o caso de a data vir com espaços.
- O exit não deixa sair se ainda houver alguém com login feito.

O que testámos
--------------
- list, versions e where contra o DS dos professores.
- Transferência entre dois ./user na mesma máquina, incluindo um ficheiro
  de ~10 MB (comparámos com cmp), um ficheiro vazio, um ficheiro que não
  existe (RGT NOK) e vários downloads ao mesmo tempo.
- Pedidos mal formados ao nosso servidor de peers (respondemos ERR ou
  RGT ERR).

Ficheiros
---------
    main.c          argumentos, ciclo com select(), leitura de comandos
    commands.c/.h   comandos do utilizador (UDP e TCP com o DS, get)
    peer.c/.h       servidor TCP de peers e download de ficheiros
    net.c/.h        funções auxiliares de sockets (UDP com timeout, read/write)
    validators.c/.h validação de UID, password, filename, label, porto, IP
    common.h        includes, constantes e variáveis globais
    Makefile
