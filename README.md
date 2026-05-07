# Digidex — Enciclopédia e Gerenciador de Digimons

Digidex é um programa de terminal escrito em **C11** com banco de dados **SQLite 3** que permite catalogar espécies de Digimons, capturá-los, interagir com eles e acompanhar suas evoluções.

## Nova versão: API pública + React

Este repositório também contém uma versão em desenvolvimento com:

- **backend em C** expondo uma API HTTP local;
- consulta à API pública **DAPI** (`https://digi-api.com/api/v1/digimon`);
- **frontend React/Vite** consumindo o backend local.

### Como executar a nova versão

Em um terminal, compile e suba o backend C:

```bash
make api
./digidex-api
```

O backend sobe em:

```text
http://localhost:8080
```

Rotas disponíveis:

```text
GET /api/health
GET /api/digimon?name=Agumon&pageSize=12
GET /api/digimon?level=Rookie&pageSize=24
```

Em outro terminal, instale as dependências do frontend e rode o React:

```bash
cd frontend
npm install
npm run dev
```

O Vite exibirá a URL local do frontend, normalmente:

```text
http://localhost:5173
```

> Observação: o backend C usa o executável `curl` para fazer a chamada HTTPS para a API pública.

---

## Dependências

- GCC (>= 7) ou MinGW no Windows
- SQLite 3 (biblioteca de desenvolvimento)
- curl CLI (para a nova versão com API pública)
- Node.js e npm (para o frontend React)

### Instalação do SQLite

```bash
# Debian/Ubuntu
sudo apt install libsqlite3-dev

# Fedora/RHEL
sudo dnf install sqlite-devel

# macOS (Homebrew)
brew install sqlite3
```

---

## Como compilar

```bash
make
```

---

## Como executar

```bash
# Usando banco persistente (digidex.db)
./digidex

# Usando banco em memória (para testes — dados perdidos ao sair)
./digidex :memory:
```

---

## Funcionalidades

| Opção | Descrição |
|-------|-----------|
| 1 | Visualizar todas as espécies cadastradas |
| 2 | Buscar espécie por nome (busca parcial) |
| 3 | Capturar novo Digimon |
| 4 | Listar Digimons capturados |
| 5 | Ver detalhes e evoluções de um capturado |
| 6 | Tentar evoluir um Digimon |
| 7 | Interagir com Digimon (aumentar amizade) |
| 8 | Gerenciar inventário de itens |
| 9 | Popular dados iniciais (seed) |
| 10 | Sair |

---

## Exemplo de uso

```
# 1. Compile e execute
make && ./digidex

# 2. Escolha a opção 9 para popular os dados iniciais
# 3. Escolha a opção 1 para ver as espécies disponíveis
# 4. Escolha a opção 3 e selecione Agumon (ID 3) para capturar
# 5. Escolha a opção 7 para interagir e aumentar amizade
# 6. Escolha a opção 8 > 2 para adicionar o item "Digivice"
# 7. Escolha a opção 6 para evoluir Agumon → Greymon
```

---

## Windows / MinGW

1. Instale o MinGW-w64.
2. Baixe os binários do SQLite3 em: https://www.sqlite.org/download.html
3. Coloque `sqlite3.h` e `libsqlite3.a` no diretório do projeto.
4. Compile com:

```bash
gcc -std=c11 -Wall -Wextra -pedantic -g -o digidex.exe \
    main.c db.c especie.c capturado.c item.c utils.c \
    -I. -L. -lsqlite3
```

---

## Troubleshooting

| Erro | Solução |
|------|---------|
| `cannot find -lsqlite3` | Instale `libsqlite3-dev` (Linux) ou adicione a lib ao path (Windows) |
| `database is locked` | Certifique-se de que não há outra instância do programa rodando |
| Stats não atualizam | Use a opção 9 para repopular os dados base e tente novamente |
| Tela não limpa | `system("clear")` pode não funcionar em alguns terminais; ignore o aviso |

---

## Estrutura de arquivos

```
digidex/
├── main.c        # Ponto de entrada e menu principal
├── db.c / db.h   # Gerenciamento de conexão SQLite
├── especie.c / especie.h  # Espécies e evoluções
├── capturado.c / capturado.h  # Digimons capturados
├── item.c / item.h  # Itens e inventário
├── utils.c / utils.h  # Utilitários e constantes
├── Makefile
└── README.md
```

---

## Licença

Projeto educacional. Digimon é propriedade da Bandai/Toei Animation.
