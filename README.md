# Recorte de Segmentos de Reta — Cohen–Sutherland, Liang–Barsky e Cyrus–Beck

Este projeto implementa três algoritmos clássicos de recorte de segmentos de reta em Computação Gráfica:

- Cohen–Sutherland

- Liang–Barsky

- Cyrus–Beck (suporta polígonos convexos arbitrários)

A aplicação permite a comparação visual e numérica dos algoritmos, exibindo o número de operações realizadas em cada execução.


## 🛠️ Requisitos

- Compilador C++ (g++)
- OpenGL
- GLUT

Para instalar dependências (Linux)
```bash
sudo apt install build-essential mesa-utils \
                 libgl1-mesa-dev libglu1-mesa-dev freeglut3-dev
```

Para compilar

```bash
g++ main.cpp -o clip -lGL -lGLU -lglut

```
Para executar

```bash
./clip
```

## 📋 Controle da Aplicação

- Botão esquerdo do mouse
    - Clique 1: início de segmento
    - Clique 2: fim do segmento
- Botão direito do mouse
    - Arrastar: define janela retangular
    - Também limpa um polígono anterior, caso exista
- Botão do meio do mouse
    - Clique múltiplo = adiciona vértices de um polígono convexo
    - Pressione ENTER para fechar o polígono

- Teclas de atalho:
  - 1 -> Seleciona algoritmo Cohen-Sutherland
  - 2 -> Seleciona algoritmo Liang-Barsky
  - 3 -> Seleciona algoritmo Cyrus-Beck
  - C -> Limpa todos os segmentos
  - H -> Mostra/oculta instruções na tela
  - ESC -> Sai do programa

## Visualização da aplicação

- Segmentos originais
    - desenhados em preto
- Segmentos recortados
    - desenhados em vermelho
- Janela de recorte
    - desenha em verde (retângulo ou polígono)
- Contagem de operações 
    - exibida abaixo das instruções

## Comparação Numérica

O código conta as operações de recorte (comparações e cálculos relevantes) em cada execução.
Isso permite comparar a complexidade prática dos três algoritmos em diferentes cenários (linhas totalmente dentro, fora ou parcialmente cortadas).

## Exemplos de uso

Para análise comparativa, recomenda-se capturar screenshots em três cenários:
    - Segmento totalmente dentro da janela
    - Segmento totalmente fora da janela
    - Segmento parcialmente cortado pela janela