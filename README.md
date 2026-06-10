# Bin Packing — ILS

Resolvedor para o **Bin Packing Problem (BPP)** unidimensional usando a
metaheurística **Iterated Local Search (ILS)**. Dado um conjunto de itens com
pesos e bins de capacidade fixa, o objetivo é empacotar todos os itens no menor
número possível de bins.

As instâncias em [`instances/`](instances/) são da família clássica
**Falkenauer U** (`u1000`, 1000 itens, capacidade 150).

## Compilação

```sh
make
```

Gera o executável `main.out`. Requer `g++` com suporte a C++17 (usado por
`std::filesystem`).

## Uso

```sh
./main.out <tempo_limite_segundos> [instancia_ou_diretorio] [arquivo_saida]
```

| Argumento | Descrição |
|-----------|-----------|
| `tempo_limite_segundos` | **Obrigatório.** Orçamento de tempo do ILS **por instância** (aceita decimais, ex.: `5` ou `2.5`). |
| `instancia_ou_diretorio` | Arquivo de instância ou diretório com várias. Padrão: `instances/`. |
| `arquivo_saida` | Se informado, grava os resultados também em CSV nesse caminho. |

### Exemplos

```sh
# Resolve uma única instância com 5 segundos de orçamento
./main.out 5 instances/Falkenauer_u1000_00.txt

# Resolve todas as instâncias do diretório, 3s cada, salvando um CSV
./main.out 3 instances/ resultados.csv
```

### Saída

Os resultados são exibidos em uma tabela legível no terminal e, opcionalmente,
gravados em CSV. As colunas são:

- **LB** — limite inferior trivial `ceil(soma dos pesos / capacidade)`; nenhuma
  solução pode usar menos bins do que isto.
- **FFD** — número de bins da solução inicial (First Fit Decreasing).
- **ILS** — número de bins da melhor solução encontrada pelo ILS.
- **Gap%** — distância relativa ao limite inferior: `100 · (ILS − LB) / LB`.

## A metaheurística ILS

O ILS alterna entre **busca local** (refinar a solução corrente até um ótimo
local) e **perturbação** (sacudir a solução para escapar desse ótimo local),
mantendo sempre a melhor solução vista. O laço principal está em
[`ils.cpp`](ils.cpp) e roda até esgotar o orçamento de tempo passado na linha de
comando.

```
solução ← FFD(instância)          // solução inicial
solução ← buscaLocal(solução)
melhor  ← solução
enquanto houver tempo:
    candidata ← perturba(melhor, k)
    candidata ← buscaLocal(candidata)
    se candidata é aceita:
        melhor ← candidata
retorna melhor
```

### Função de avaliação (fitness)

Minimizar diretamente o número de bins dá uma paisagem de busca muito "plana":
muitos movimentos não mudam a contagem de bins, então o algoritmo não consegue
distinguir uma solução boa de outra. Para guiar a busca usamos o **fitness de
Falkenauer**:

```
fitness = (1/N) · Σ (carga_do_bin / capacidade)²
```

onde `N` é o número de bins. Por ser **convexo** (expoente 2), ele recompensa
bins **muito cheios** (e, como consequência, bins quase vazios fáceis de
eliminar) em vez de uma distribuição uniforme da carga. Maximizar esse fitness
empurra a busca na direção de soluções com menos bins, mas oferecendo um
gradiente suave para comparar soluções de mesma contagem.

### Solução inicial — FFD

A construção inicial usa **First Fit Decreasing** ([`generative/ffd.cpp`](generative/ffd.cpp)):
ordena os itens por peso decrescente e coloca cada um no **primeiro** bin onde
couber, abrindo um bin novo se necessário. É uma heurística rápida e de boa
qualidade (garante no máximo `11/9 · OPT + 1` bins), dando um ponto de partida
sólido para o ILS refinar.

### Busca local — vizinhança de *realocação* (move/shift)

A busca local ([`ILS::localSearch`](ils.cpp)) explora a vizinhança de
**realocação de um item**: tentar mover um único item do seu bin atual para
**outro bin onde ele caiba**.

- Estratégia de aceitação: **first-improvement**. Assim que um movimento
  aumenta o fitness, ele é aplicado e a varredura recomeça do zero.
- A busca itera até atingir um **ótimo local** (nenhuma realocação isolada
  melhora o fitness).
- Ao final, bins que ficaram vazios são removidos (`removeEmptyBins`).

O efeito prático é "esvaziar" gradualmente os bins menos preenchidos,
concentrando carga nos demais até que algum bin possa ser eliminado por
completo — reduzindo a contagem total.

### Perturbação — *ruin & recreate* aleatorizado

Quando a busca local trava num ótimo local, a perturbação
([`ILS::perturb`](ils.cpp)) escapa dele com uma estratégia de
**destruição e reconstrução** parcial, controlada pelo parâmetro `k`:

**Destruição.** Os bins são ordenados por carga e selecionamos `k` bins para
destruir, **liberando seus itens**. Em vez de sempre destruir os `k` bins menos
cheios (o que seria determinístico e repetitivo), sorteamos `k` bins dentro de
um conjunto maior de candidatos (os `~3k` menos preenchidos). Isso prioriza
desmanchar bins ruins, mas adiciona a aleatoriedade que o ILS precisa para
diversificar.

**Reconstrução.** Os itens liberados são reordenados por peso decrescente (estilo
FFD), porém com **empates desempatados aleatoriamente**, e cada item é reinserido
num bin viável **escolhido ao acaso** entre todos os que o comportam (não
necessariamente o primeiro). Se nenhum bin existente comporta o item, abre-se um
bin novo. Essa reinserção aleatorizada evita reconstruir exatamente a mesma
solução que acabou de ser destruída.

**Intensidade adaptativa.** `k` é recalculado a cada iteração como
`~10% do número de bins` da melhor solução corrente (com mínimo de 2). Assim a
intensidade da perturbação acompanha a escala da instância.

### Critério de aceitação

Uma candidata substitui a melhor solução (`best`) quando:

```
candidata.bins ≤ melhor.bins   E   fitness(candidata) > fitness(melhor)
```

Ou seja, só aceitamos soluções que **não pioram** o número de bins e que
**melhoram** o fitness. É uma aceitação elitista (*better-accept*): o ILS
sempre perturba a partir da melhor solução conhecida, favorecendo intensificação.

### Critério de parada

O laço roda até **esgotar o tempo limite** (em segundos) informado na linha de
comando, medido com `std::chrono::steady_clock`. A busca também encerra caso a
solução fique pequena demais para ser perturbada (menos de 3 bins).

## Estrutura do código

| Arquivo | Responsabilidade |
|---------|------------------|
| [`main.cpp`](main.cpp) | CLI, carregamento das instâncias, relatório (tabela + CSV). |
| [`ils.cpp`](ils.cpp) / [`ils.hpp`](ils.hpp) | Metaheurística ILS: laço, busca local, perturbação, fitness. |
| [`generative/ffd.cpp`](generative/ffd.cpp) | Heurística construtiva First Fit Decreasing. |
| [`data-structures/`](data-structures/) | `Instance`, `Solution`, `Bin`, `Item`. |
