# 🎲 Sistema de Gerenciamento de RPG — *Ecos do Abismo*

Sistema de gerenciamento de RPG de mesa desenvolvido em **C** para execução em terminal puro, criado para a disciplina de **Programação e Algoritmos** por Giuliann, Pereira, Renan e Christian. O projeto permite gerenciar campanhas, fichas de personagens, bestiário de monstros, sessões de combate por turnos e rolagem de dados com interface estilizada via códigos ANSI.

## 📋 Índice

- [Funcionalidades](#-funcionalidades)
- [Arquitetura do Projeto](#-arquitetura-do-projeto)
- [Estrutura de Pastas](#-estrutura-de-pastas)
- [Compilação e Execução](#-compilação-e-execução)
- [Divisão da Equipe](#-divisão-da-equipe)
- [Regras de Desenvolvimento e Git](#-regras-de-desenvolvimento-e-git)
- [Padrão Visual e Acessibilidade](#-padrão-visual-e-acessibilidade)

## ✨ Funcionalidades

- **Interface Terminal Pura (ANSI):** layout organizado com painéis, barras de vida dinâmicas e navegação por menus sem dependência de bibliotecas externas como `ncurses`.
- **Persistência Binária:** salvamento e carregamento automático de campanhas, fichas e estado do sistema em um único arquivo (`ecos_do_abismo.dat`) usando `fread`/`fwrite`.
- **Gestão de Campanhas:**
  - cálculo automático do nível do grupo (média dos personagens) e contagem de jogadores (2 a 8);
  - controle de sessões, registro de última sessão e alteração de estado (*Ativa*, *Pausada*, *Concluída*);
  - campanha demonstrativa pré-configurada: **A Coroa de Cinzas**.
- **Criação Completa de Fichas:**
  - **Personagens:** atributos (rolagem 4d6, padrão ou manual), raça, classe, nível, PV, origem, habilidades, equipamentos e característica única;
  - **Monstros:** tipo, tamanho, nível de desafio, PV, bônus de iniciativa, ataques, resistências, comportamento e características do encontro.
- **Sistema de Combate:**
  - rolagem de iniciativa automática (`d20 + modificador`) com opção de entrada manual;
  - lista de combatentes sempre ordenada, controle de turnos e rodadas, aplicação de dano, cura e remoção de combatentes.
- **Relatórios (opção 7):** painel de cadastros/sessões, censo e risco por PV, ranking de dano, resumo por partida/data, eficiência tática e cruzamentos por tipo, origem e dia da semana. A categoria é o tipo do combatente (Jogador/Monstro), com a origem da ação (Básico/Magia/Item/Manual) como segunda dimensão.
- **Identificação histórica:** novas partidas gravam `storage/combatentes_<partida>.txt` como arquivo lateral com nome, tipo e PV final. Arquivos de turnos e fichas existentes mantêm seus formatos; partidas antigas sem o mapa aparecem identificadas pelo código do combatente.
- **Rolagem de Dados:** simulador de `d20` com animação no terminal e histórico de rolagens.

## 🏗️ Arquitetura do Projeto

O sistema segue uma arquitetura em **três camadas**, onde cada camada conhece apenas a camada imediatamente inferior. O cabeçalho único `rpg.h` atua como ponto de entrada para todos os arquivos `.c`.

```text
rpg.h      -> Reúne as bibliotecas padrão e todos os .h do projeto (sem código/structs)
TELAS      -> main · sistema · campanha · menu · personagem · monstro · combate · dados
NÚCLEO     -> util (UI ANSI, entrada segura, painéis) · storage (arquivo binário)
MODELO     -> modelos.h (structs e constantes) · sistema (regras do Ecos do Abismo)
```

### Regras dos Cabeçalhos

1. Todo arquivo `.c` inclui **apenas** `#include "rpg.h"`.
2. Os arquivos `.h` de cada módulo possuem *include guards*, declaram apenas assinaturas de funções e incluem no máximo `modelos.h` (evitando dependências circulares).
3. Não há variáveis globais definidas em `.h`; o estado da campanha é trafegado por ponteiro (`Campanha *c`).

## 📁 Estrutura de Pastas

```text
rpg/
├── Makefile
├── src/
│   ├── rpg.h           # Cabeçalho único (reúne todos os includes)
│   ├── main.c          # Loop principal
│   ├── modelos.h       # Structs e constantes (contrato do grupo)
│   ├── util.h/.c       # UI ANSI, leitura segura, painéis, barra de vida, datas
│   ├── sistema.h/.c    # Definição do Ecos do Abismo + tela de seleção
│   ├── storage.h/.c    # Persistência em arquivo binário
│   ├── campanha.h/.c   # Lista de campanhas, cards, demo "A Coroa de Cinzas"
│   ├── menu.h/.c       # Menu lateral e navegação da campanha
│   ├── personagem.h/.c # Listagem e formulário de personagens
│   ├── monstro.h/.c    # Listagem e formulário de monstros
│   ├── combate.h/.c    # Iniciativa, turnos, rodadas, dano e cura
│   └── dados.h/.c      # Rolagem de d20 com animação e histórico
└── ecos_do_abismo.dat  # Gerado automaticamente em tempo de execução
```

## 🚀 Compilação e Execução

### Pré-requisitos

- Compilador **GCC** (ou compatível com C99/C11)
- Utilitário **Make**
- Terminal com suporte a códigos de escape ANSI (Linux, WSL ou Windows Terminal)

### Comandos

```bash
# Clonar o repositório
git clone <url-do-repositorio>
cd rpg

# Compilar o projeto
make

# Executar o sistema
./rpg

# Compilar e executar o teste dos relatórios
make teste_relatorios
```

Para limpar os arquivos objeto `.o` e o executável, utilize `make clean`.

## 👥 Divisão da Equipe

O projeto foi dividido de forma equilibrada (36 pontos de esforço total, 9 por integrante):

| Integrante | Módulos responsáveis | Entregas principais |
|---|---|---|
| **Giuliann** | `util` · `menu` · `main.c` | Base visual ANSI, leitura segura, layout lado a lado, menu lateral e loop principal. |
| **Pereira** | `modelos.h` · `storage` · `campanha` | Contrato de structs, persistência binária, cards de campanha e demo *A Coroa de Cinzas*. |
| **Renan** | `personagem` · `monstro` · `sistema` | Fichas e formulários completos, geração de atributos e regras do *Ecos do Abismo*. |
| **Christian** | `combate` · `dados` · `Makefile` · `rpg.h` | Gerenciador de combate, iniciativa, `d20` animado, build do projeto e cabeçalho único. |

## 🔧 Regras de Desenvolvimento e Git

- **Branches:** cada integrante trabalha em sua própria branch dedicada.
- **Arquivos críticos:**
  - apenas **Pereira** altera `modelos.h`;
  - apenas **Christian** altera `rpg.h` e `Makefile`.
- **Integração:** o *merge* para a branch `main` só é permitido após compilação limpa, **sem warnings**.

## 🎨 Padrão Visual e Acessibilidade

A interface utiliza a paleta padrão de **16 cores ANSI** para fundo escuro, garantindo compatibilidade e leitura clara. **Regra de ouro:** a cor nunca é a única forma de transmitir informação (barras de vida exibem valores numéricos, o turno ativo usa `▶` e combatentes caídos exibem `✝`).

| Papel | Cor ANSI | Aplicação |
|---|---|---|
| **Destaque** | Negrito | Nomes, títulos, item selecionado |
| **Sistema / Campanha** | Magenta / Ciano | Menu lateral |
| **Sucesso / Vida Alta** | Verde | PV > 50%, status *Ativa*, botão novo |
| **Alerta / Vida Média** | Amarelo | PV 25–50%, *Pausada*, rodada, turno atual, 20 natural |
| **Perigo / Vida Baixa** | Vermelho | PV ≤ 25%, monstros, erros, 1 natural |
| **Informação** | Ciano | Jogadores, resultado normal do dado |
| **Secundário** | Cinza | Bordas, textos de ajuda, combatente caído |
