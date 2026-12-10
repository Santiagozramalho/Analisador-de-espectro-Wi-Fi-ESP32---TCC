# Analisador de espectro Wi-Fi com ESP32-S3

Dispositivo portátil, de baixo custo, que varre as redes Wi-Fi da faixa de 2,4 GHz, calcula um índice de interferência para cada canal e recomenda o canal mais adequado para a configuração de um novo ponto de acesso. O resultado é exibido em um display TFT, sem necessidade de computador.

Projeto desenvolvido como Trabalho de Conclusão de Curso (TCC) em Engenharia de Controle e Automação, na Universidade Federal de Pelotas (UFPel), em 2026.

## O que o dispositivo faz

- Varre as redes Wi-Fi ao redor e coleta SSID, RSSI e canal de operação de cada uma (até 15 redes).
- Calcula o índice de interferência dos canais 1 a 13, ponderado pela intensidade do sinal e pela proximidade entre canais.
- Executa 5 varreduras por análise e recomenda o canal de menor score médio.
- Mostra a lista de redes e o gráfico espectral, com o canal recomendado destacado.
- Classifica o ambiente em cinco níveis: Livre, Leve, Moderado, Intenso e Saturado.
- Envia os dados de cada análise pela porta serial (115200 baud) para registro em computador.

O canal 14 não é considerado, pois está fora do intervalo autorizado pela Anatel para equipamentos de radiação restrita.

## Hardware

| Componente | Descrição |
|---|---|
| Microcontrolador | Módulo DevKit com ESP32-S3-WROOM-1 |
| Display | TFT de 2,8 polegadas, controlador ILI9341, 320 x 240 pixels (paisagem), interface SPI |
| Toque resistivo | Controlador XPT2046 presente na placa, não utilizado pelo firmware desta versão |
| Entrada | Dois botões de pressão com resistor de pull-down de 1 kΩ |
| Alimentação | Bateria LiPo de 3,7 V e 1.800 mAh, módulo de carga TP4056 (USB-C), chave deslizante e conversor elevador de tensão para 5 V |

### Ligações (pinos)

Display, configurado em `User_Setup.h`:

| Sinal | Pino |
|---|---|
| SCLK | 46 |
| MOSI | 9 |
| MISO | 20 |
| CS | 12 |
| DC | 10 |
| Backlight | 3 |

Controlador de toque (XPT2046, barramento SPI próprio):

| Sinal | Pino |
|---|---|
| IRQ | 16 |
| MOSI | 18 |
| MISO | 17 |
| CLK | 19 |
| CS | 8 |

Botões:

| Botão | Pino |
|---|---|
| Esquerdo | GPIO4 |
| Direito | GPIO2 |

## Como o canal é escolhido

1. O RSSI de cada rede (em dBm) é limitado ao intervalo de -90 a -30 dBm e normalizado para uma intensidade de 0 a 100.
2. Para cada canal candidato `c`, o índice de interferência `J` soma as intensidades das redes, multiplicadas por um peso que depende da distância em canais entre a rede e `c`:

   | Distância (canais) | 0 | 1 | 2 | 3 | 4 ou mais |
   |---|---|---|---|---|---|
   | Peso | 1,00 | 0,70 | 0,35 | 0,10 | 0 |

3. `N` é o número de redes que sobrepõem o canal e têm RSSI de -82 dBm ou mais.
4. O score do canal é `S = J + N`. Quanto menor, melhor.
5. As 5 varreduras são consolidadas pela média, e o canal recomendado é o de menor score médio. Em caso de empate, vale o de menor número.

A classificação do ambiente usa a média de `J` nos 13 canais: menor que 20 (Livre), menor que 40 (Leve), menor que 60 (Moderado), menor que 80 (Intenso) e 80 ou mais (Saturado). Os pesos e os limiares foram definidos de forma empírica.

## Como usar

1. Ligue o dispositivo pela chave deslizante. A tela inicial aparece por 5 segundos e a primeira análise começa em seguida.
2. Durante a coleta, a tela mostra "Varredura r/5". A coleta leva cerca de 16 segundos e os botões não respondem nesse intervalo.
3. Ao final, a tela de lista de redes é exibida.

| Tela | Botão direito (GPIO2) | Botão esquerdo (GPIO4) |
|---|---|---|
| Lista de redes | Exibe o gráfico espectral | Executa nova análise e atualiza a lista |
| Gráfico espectral | Sem ação | Executa nova análise e volta à lista |

No gráfico, o canal recomendado aparece marcado por um triângulo e uma linha verticais verdes. O topo da tela mostra o número do canal e a classificação do ambiente.

## Como compilar e gravar

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software) e o pacote de placas **esp32** (Espressif Systems) pelo Gerenciador de Placas.
2. Instale as bibliotecas pelo Gerenciador de Bibliotecas:
   - [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) (versão 2.5.43 usada neste projeto)
   - XPT2046_Touchscreen
3. Substitua o arquivo `User_Setup.h` da biblioteca TFT_eSPI pelo que está neste repositório (pasta `tft_espi_config`). Sem isso, o display não funciona com os pinos acima.
4. Abra o arquivo `Espectograma2_4_atualizacao_limiar_serial.ino`. Os demais arquivos `.ino` da pasta são carregados automaticamente pela IDE.
5. Selecione a placa ESP32-S3 correspondente ao seu DevKit e a porta serial, e clique em **Carregar**.

Para acompanhar os registros de cada análise, abra o Monitor Serial em 115200 baud.

## Estrutura do repositório

```
Espectograma2_4_atualizacao_limiar_serial/
    Espectograma2_4_atualizacao_limiar_serial.ino   programa principal (setup, laço, telas)
    Coleta_Dados.ino                                varredura Wi-Fi e extração de SSID, RSSI e canal
    Decisao.ino                                     cálculo de J, N, score e escolha do canal
    Visual.ino                                      lista de redes e gráfico espectral
    Botoes.ino                                      leitura dos botões
tft_espi_config/
    User_Setup.h                                    configuração da biblioteca TFT_eSPI
TESTE 2.4 - OFICINA/                                registros dos três ensaios descritos no TCC (imagens, registros em texto e fotos das telas)
TESTE 2.4 - COTADA 209/                             testes adicionais (imagens, registros em texto e fotos das telas)
```

A pasta do sketch precisa ter o mesmo nome do arquivo `.ino` principal, exigência da Arduino IDE.

## Constantes principais

Definidas no início do arquivo principal:

| Constante | Valor | Função |
|---|---|---|
| `MAX_NETWORKS` | 15 | Máximo de redes armazenadas |
| `NUM_CANAIS` | 13 | Canais avaliados (1 a 13) |
| `NUM_VARREDURAS` | 5 | Varreduras por análise |
| `LIMIAR_DETECCAO` | -82 dBm | Limiar para contar uma rede em `N` |
## Ensaios realizados

Em 19 de novembro de 2026, três ensaios usaram uma rede de teste configurada nos canais 1, 6 e 11, a cerca de 3 metros do dispositivo, com o software inSSIDer como referência.

| Rede de teste (canal) | Canal recomendado | Afastamento (canais) |
|---|---|---|
| 1 | 7 | 6 |
| 6 | 13 | 7 |
| 11 | 2 | 9 |

Nos três casos, o canal recomendado ficou fora da faixa de peso não nulo da rede de teste. Os detalhes estão no texto do TCC.

## Limitações

- O ESP32-S3 opera apenas em 2,4 GHz. Redes exclusivamente de 5 GHz não são vistas.
- A largura de banda é fixada em 20 MHz para todas as redes, pois a biblioteca `WiFi.h` do Arduino não informa esse dado.
- Até 15 redes são consideradas. Em ambientes mais densos, as excedentes ficam de fora do cálculo.
- O RSSI medido depende do chipset e da antena (PCB integrada do módulo), e não é uma medida absoluta.
- A classificação do ambiente não foi avaliada de forma específica nos ensaios.
- A lista e o gráfico mostram a última varredura, enquanto o canal recomendado vem da média das cinco.

## Trabalhos futuros

- Navegação por toque, usando o XPT2046 já presente na placa.
- Leitura da largura de banda real (20 ou 40 MHz) pela API nativa do ESP-IDF.
- Exibição, na lista e no gráfico, de todas as redes consideradas nas cinco varreduras.
- Calibração dos pesos e dos limiares, e comparação com outras abordagens.
- Placa de circuito impresso com antena externa e invólucro em impressão 3D.

## Autor

Santiago Zarnott Ramalho
Engenharia de Controle e Automação, Universidade Federal de Pelotas (UFPel)

