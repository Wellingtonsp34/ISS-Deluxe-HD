# ISS Deluxe HD

**International Superstar Soccer Deluxe**, do Super Nintendo, com imagem em HD no PC.

O jogo original continua rodando por baixo: mesma velocidade, mesmas jogadas, mesmos
campeonatos e mesma dificuldade. O que muda é o que você vê: campo, jogadores, estádios,
menus e letras em alta definição, com os textos em português do Brasil.

**[Baixar o pacote para PC (sem ROM)](https://github.com/Wellingtonsp34/ISS-Deluxe-HD/releases/tag/pc-1)**

![Antes e depois](imagens/antes-e-depois.gif)

**[⬇ Baixar o vídeo da gameplay: Super Nintendo x HD (40 segundos, Full HD, 60 quadros)](https://github.com/Wellingtonsp34/ISS-Deluxe-HD/raw/refs/heads/main/video/gameplay.mp4)**

## Antes e depois

As duas metades mostram o mesmo instante do jogo.

![Jogo](imagens/jogo.jpg)
![Gol](imagens/gol.jpg)
![Comemoração](imagens/comemoracao.jpg)
![Telão do estádio](imagens/telao.jpg)
![Neve](imagens/neve.jpg)
![Menu](imagens/menu.jpg)
![Escolha do time](imagens/times.jpg)

## O que tem

- Imagem em HD no jogo inteiro, em tela larga
- Textos em português do Brasil
- Câmera clássica, a mesma do Super Nintendo, e outras opções
- Controle de Xbox, PlayStation ou USB, e teclado, com os botões no padrão do Super Nintendo
- Um ou dois jogadores
- Salvar e carregar a qualquer momento
- Tela cheia ou janela

O jogo abre no modo **Original em HD**. Quem quiser novidades (câmeras 3D, jogadas novas,
filtros) liga o modo **Melhorado** na tela de opções, com F1.

## Como jogar

Precisa de Windows 10 ou 11 de 64 bits e do **seu próprio jogo original**. A ROM não está
aqui e não será enviada a ninguém. Por favor, não peça.

1. Baixe o pacote para PC em [Releases](https://github.com/Wellingtonsp34/ISS-Deluxe-HD/releases/tag/pc-1) e extraia o ZIP.
2. Coloque na pasta do jogo o arquivo `International Superstar Soccer Deluxe (USA).sfc`.
3. Abra `ISS Deluxe HD.exe`.

O programa não tem assinatura digital, então o Windows pode mostrar um aviso na primeira vez.

## Botões

| Ação | Super Nintendo | PlayStation | Xbox | Teclado |
|---|---|---|---|---|
| Passe | B | X | A | X |
| Lançamento | A | Bolinha | B | C |
| Chute | X | Triângulo | Y | D |
| Corrida | Y | Quadrado | X | S |
| Troca de jogador | R | R1 | RB | F |
| Andar | direcional | direcional ou analógico | direcional ou analógico | setas |
| Start | START | Options | Menu | Enter |

| Tecla | O que faz |
|---|---|
| F1 | opções |
| F2 | troca entre HD e a imagem original |
| F3 | muda a câmera |
| F5 / F8 | salva / carrega |
| F11 | tela cheia ou janela |

## Código

| Pasta | O que é |
|---|---|
| `fonte` | o programa do jogo, em C++ com Direct3D 11 (comece por `principal.cpp`) |
| `instalador` | o programa que instala e desinstala |

O programa roda o jogo original no núcleo Snes9x (libretro). A cada passo ele lê a memória
do jogo, descobre quem está em campo, em que pose e onde, e desenha tudo de novo em HD.
O arquivo da ROM nunca é alterado.

### Como compilar

1. Baixe o [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) e descompacte.
2. Crie a variável de ambiente `LLVM_MINGW` com o caminho dessa pasta.
3. Dê dois cliques em `compilar.bat`. Os programas saem na pasta `saida`.

O código-fonte está neste repositório. O pacote para PC em Releases inclui as pastas `dados` e `motor`, necessárias para abrir o jogo.

## Licença: use à vontade e dê os créditos

O código-fonte é aberto. Qualquer pessoa pode usar, estudar, mudar e distribuir, inclusive em
outros projetos. Só é preciso **manter os créditos ao Wellington**, autor do projeto, deixando o
aviso do arquivo [LICENSE](LICENSE) (licença MIT) junto com o código. Um exemplo de crédito:

> Baseado no ISS Deluxe HD, de Wellington.

A licença vale só para o código deste repositório. Ela não cobre o jogo original, as imagens, os
sons, os nomes e as marcas, que são dos seus donos, nem o Snes9x, que tem licença própria.

## Créditos

- Projeto: Wellington.
- Motor: [Snes9x](https://github.com/snes9xgit/snes9x), da equipe do Snes9x. Só pode ser
  usado sem fins comerciais.
- Instrumentos das músicas novas: MuseScore General SoundFont (licença MIT), de
  S. Christian Collins e colaboradores.

## Aviso

Projeto de fã, gratuito e sem fins comerciais. Não tem ligação com a Konami nem com a
Nintendo. International Superstar Soccer Deluxe, nomes e marcas pertencem aos seus donos.
