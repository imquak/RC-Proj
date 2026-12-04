NetBoX - Projeto de Redes de Computadores (Fase III)
2026/2027 - Grupo 67

Compilação
----------
Executar "make" na pasta do projeto. O executável "user" é criado na
mesma pasta. Para limpar os ficheiros objeto e o executável, correr
"make clean".

Compila sem avisos em Ubuntu (gcc -Wall -Wextra -O2).


Execução
--------
    ./user -m peerport [-n DSIP] [-p DSport] [-d]

-m peerport : porto TCP obrigatório onde a aplicação aceita pedidos de
              outros utilizadores.
-n DSIP     : endereço IPv4 do Directory Server (omissão: 193.136.138.142).
-p DSport   : porto do Directory Server (omissão: 59000).
-d          : opção extra de debug para mostrar as mensagens enviadas e
              recebidas (UDP e TCP).


Comandos suportados
-------------------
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

Nota: o comando "where" aparece na secção 2 e 4.1 do enunciado mas não
na lista da secção 3.1, pelo que foi disponibilizado também como comando
direto além de ser usado internamente pelo "get".


Funcionamento do get e do servidor P2P
--------------------------------------
- O comando "get" usa a lista de peers devolvida pelo último "versions"
  para esse ficheiro; se ainda não existir em cache, pede-a ao DS via VRS.
- Para cada peer marcado como AVL (ignorando o próprio UID), confirma a
  disponibilidade e o IP/porto atuais com WHR e tenta transferir via GET.
  Se um peer falhar ou responder RGT NOK, passa ao seguinte.
- O ficheiro é gravado primeiro em ".<filename>.part" e só é renomeado
  para "<filename>" depois de todos os bytes chegarem, evitando ficheiros
  corrompidos se a ligação cair a meio (substitui se já existir).
- No servidor TCP local, são servidos ficheiros regulares existentes na
  diretoria atual até 10 MB (10 000 000 bytes) com nome válido segundo a
  secção 4.4 (como '/' não é permitido, não há acesso fora da pasta).


Concorrência e fiabilidade
--------------------------
- O ciclo principal usa select() sobre o stdin e o socket de escuta TCP,
  permitindo atender pedidos de outros peers sem bloquear o terminal.
- O stdin é lido diretamente com read() (com buffer de linha) em vez de
  fgets(), evitando que comandos colados em bloco fiquem retidos no
  buffer do stdio sem o select() detetar.
- Cada pedido GET recebido é atendido num processo filho (fork()), com
  SIGCHLD e SIGPIPE ignorados para evitar processos zombie e falhas ao
  escrever em sockets fechados.
- Os pedidos UDP ao DS têm timeout de 3 segundos e até 3 tentativas.
- As ligações TCP têm timeout de 10 segundos e tratam leituras e escritas
  parciais (write_all, read_all e read_line). O cabeçalho RGT é lido
  byte a byte (read_token) para não consumir dados binários do ficheiro.
- No comando "versions", a data de publicação é lida até ao token AVL
  ou NAV para suportar formatos de data/hora com espaços.
- Erros de rede ou mensagens inválidas não encerram o programa; a saída
  só ocorre com "exit" (após logout) ou EOF no stdin.


Testes realizados
-----------------
- Compilação limpa em Ubuntu (gcc 11.4.0, -Wall -Wextra -O2).
- Validações locais dos limites da secção 4.4 (UID, password, IPv4,
  porto, filename até 24 caracteres, label, ficheiros > 10 MB e pastas).
- Retentativas e timeout total em UDP sem terminar a aplicação.
- Transferência P2P entre duas instâncias ./user para ficheiros de
  10 000 000 bytes, ficheiros binários, ficheiros vazios (0 bytes),
  transferências concorrentes e pedidos inválidos (ERR / RGT ERR / RGT NOK).
- Tratamento de ligações TCP interrompidas a meio e leituras fragmentadas
  contra servidor de testes local.


Estrutura de ficheiros
----------------------
    main.c          argumentos, ciclo select(), leitura e despacho de comandos
    commands.c/.h   lógica dos comandos UDP/TCP com o DS e do comando get
    peer.c/.h       servidor TCP de peers (fork) e cliente de download P2P
    net.c/.h        pedidos UDP com retentativa e utilitários TCP
    validators.c/.h validação de sessão, parâmetros do protocolo e ficheiros
    common.h        includes, constantes do protocolo e variáveis globais
    Makefile        regras de compilação para gerar o executável ./user
    readme.txt      este ficheiro

(Nota: user.c corresponde a uma versão inicial monolítica anterior à
divisão em módulos e não é compilado pelo Makefile.)
