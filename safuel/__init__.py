"""safuel - sistema de combustível e manutenção para GTA: San Andreas (PS2).

O mod não altera a ISO. Ele conversa com o PCSX2 pelo protocolo PINE
(socket local) e lê/escreve a memória do Emotion Engine enquanto o jogo roda,
aplicando a simulação de tanque, posto e oficina.

Módulos principais:

* :mod:`safuel.pine`      - cliente do protocolo PINE (leitura/escrita de memória)
* :mod:`safuel.memory`    - acesso tipado (u8..f64) em cima do PINE
* :mod:`safuel.scan`      - scanner de memória estilo "Cheat Engine" (para calibrar)
* :mod:`safuel.addresses` - livro de endereços calibrados (JSON)
* :mod:`safuel.physics`   - modelo de consumo/manutenção (puro, testável)
* :mod:`safuel.stations`  - cadastro de postos
* :mod:`safuel.mod`       - loop principal do mod
* :mod:`safuel.hud`       - HUD (janela flutuante ou console)
* :mod:`safuel.cli`       - interface de linha de comando
"""

__version__ = "0.1.0"
