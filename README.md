# The Adventures of Tintin — port para R36S

Port em andamento para o R36S (dArkOS), feito por **Gabriel Thiego e Gaia**.

> Este repositório **não contém arquivos do jogo** (sem APK, OBB, dados, texturas ou som).
> Use a sua cópia legal do jogo. Aqui ficam só técnica, estado e ferramentas do port.

## Estado (2026-12-30)

- **Motor/origem:** Gameloft nativo 32 bits (armhf), GLESv2
- **Estado:** Em produção — pixel real provado no R36S a 60 quadros, imagem ainda cortada
- **Próximo passo:** Escala da imagem, dados completos no aparelho, som, controle padrão e save.

## Técnica

Host próprio carregando as bibliotecas 32 bits do jogo, janela SDL/KMSDRM (rota EGL/GBM travava e foi abandonada). Dados completos conferidos localmente, fora do repositório.

## Padrão da dupla

- Controle completo botão por botão; exceção só documentada na ficha do jogo.
- Jogo touch sem gamepad: técnica do quadradinho (botão físico = toque no retângulo real do botão da tela).
- Select mostra/esconde a seta sem matar os botões; alavanca esquerda é o personagem.
- Desempenho: primeiro o grosso (memória/CPU), depois detalhes, por último perfume.
  Textura menor, som pré-carregado fora e o que ocupar memória sai primeiro;
  quebrou alguma coisa, volta um por vez com backup nomeado.
- Sonda em todo jogo: quadros, memória, botões e erro exato no log.
- Trava de loja/licença não se quebra nem se falsifica.

## Créditos

- Port: **Gabriel Thiego e Gaia**
- Técnicas de referência da comunidade R36S, creditadas em cada ficha quando usadas
  (ex.: Riosporteador124/Dani, Bruno Alves).
- The Adventures of Tintin pertence aos seus respectivos detentores de direitos.

## De onde veio o conhecimento

- Host ARMhf e janela SDL/KMSDRM: escrito pela dupla (sozinha); primo FIFA 14 do Dani como referência de jogo 32 bits com nativo nos assets e touch no HUD.
- Referências gerais: Riosporteador124 (Dani), Bruno Alves (log/atualização e ports de 2 GB), PortVerse (comunidade) e NextOS (ports de referência), creditados quando usados; o resto é estudo/trabalho próprio da dupla.
