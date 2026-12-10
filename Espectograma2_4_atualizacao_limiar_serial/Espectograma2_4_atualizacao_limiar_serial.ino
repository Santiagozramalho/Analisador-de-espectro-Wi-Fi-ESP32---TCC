#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "WiFi.h"
//#include "esp_wifi.h"

TFT_eSPI tft = TFT_eSPI();

// Touchscreen pins
#define XPT2046_IRQ 16   
#define XPT2046_MOSI 18  
#define XPT2046_MISO 17  
#define XPT2046_CLK 19   
#define XPT2046_CS 8    

SPIClass touchscreenSPI = SPIClass(VSPI);
XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define FONT_SIZE 1  
#define LINE_HEIGHT 16 
#define MAX_NETWORKS 15  
#define NUM_CANAIS 13   // Canais 1 a 13 (o canal 14 nao e autorizado pela Anatel)
#define NUM_VARREDURAS 5  // Varreduras (rodadas) executadas a cada analise
#define VERSAO "2.4"          // identificacao da versao nos registros do Serial
#define LIMIAR_DETECCAO (-82)  // dBm: abaixo disso a rede nao conta (deteccao de preambulo, CCA do 802.11 OFDM em 20 MHz)
//#define LIMIAR_PLENO (-62)     // dBm: a partir daqui a rede conta por inteiro (deteccao de energia, CCA)
#define FATOR_REDES 1          // pontos de score por rede que sobrepoe o canal (ajustado empiricamente)
#define BAR_HEIGHT 15   // Altura das barras do gráfico
#define BAR_SPACING 5   // Espaço entre as barras
#define GRAPH_X_START 30 // Margem esquerda do gráfico

// GPIOs para botões
#define BTDIREITAPIN 2  
#define BTESQUERDAPIN 4  

// GPIOs para controle do display
#define BACKLIGHT_PIN 3  // Controle do backlight
#define RESET_PIN 1      // Reset do display
#define CS_PIN 12         // Chip Select do display (TFT_eSPI usa por padrão)
#define RGBPIN 48
#define RGBPIN2 47

#define LOG_SSID 1   // 1 = imprime o nome da rede no registro; 0 = so o codigo (hash)

int centerX = SCREEN_WIDTH / 2;
int BTDIREITA, BTESQUERDA;

int totalRedes = 0;
int redesEncontradas = 0;   // [Serial] total encontrado na varredura (antes do limite de MAX_NETWORKS)
int numExecucao = 0;        // [Serial] contador de execucoes desde a inicializacao
float mediaAmbiente = 0;    // [Serial] interferencia media consolidada (para o registro)
struct RedeWifi{ //Agrupamento de variáveis, cada rede cria um "pacote"
    String ssid;
    int rssi;
    int canal;
    int largura;
};

RedeWifi redes[MAX_NETWORKS];

struct CanalWifi{
    int canal;
    float interferencia;
    float score;
    float qtdRedes;
    bool recomendado;
};

CanalWifi canais[NUM_CANAIS];

// Acumuladores entre as rodadas de varredura
float somaInterf[NUM_CANAIS];
float somaQtd[NUM_CANAIS];
int votos[NUM_CANAIS];      // quantas rodadas elegeram cada canal como o melhor
int rodadasValidas = 0;

int melhorCanal = 1;
float melhorScore = 999999.0;

enum Tela {
    TELA_LISTA,
    TELA_GRAFICO
};

Tela telaAtual = TELA_LISTA;

String classificacaoAmbiente;

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(50);

    // Configurar GPIOs do display
    pinMode(BACKLIGHT_PIN, OUTPUT);
    pinMode(RESET_PIN, OUTPUT);
    pinMode(CS_PIN, OUTPUT);
    pinMode(RGBPIN, OUTPUT);
    pinMode(RGBPIN2, OUTPUT);

    digitalWrite(BACKLIGHT_PIN, HIGH);  // Liga backlight
    digitalWrite(RESET_PIN, LOW);       // Inicializa reset
    digitalWrite(CS_PIN, LOW);          // Ativa comunicação SPI

    // Definir GPIOs com pull-down para evitar falsos acionamentos
    pinMode(BTDIREITAPIN, INPUT);
    pinMode(BTESQUERDAPIN, INPUT);

    touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
    touchscreen.begin(touchscreenSPI);
    touchscreen.setRotation(3);

    tft.init();
    tft.setRotation(3);
    digitalWrite(RGBPIN, HIGH); 
    digitalWrite(RGBPIN2, HIGH); 
    digitalWrite(BACKLIGHT_PIN, HIGH);
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawCentreString("Analisador de espectro WI-FI", centerX, 10, FONT_SIZE + 1);
    tft.drawCentreString("Inicializando...", centerX, 40, FONT_SIZE);
    delay(5000);

    if(scanWifi())
        showListaRedes();
    telaAtual = TELA_LISTA;
}




void loop() {
    //lista_redes();
    BTESQUERDA = readbt_esq();
    BTDIREITA = readbt_dir();

  if(BTDIREITA == HIGH){
    Serial.printf("botao direita high\n");
    if(telaAtual == TELA_LISTA){
        plot_wifi_graph();
        telaAtual = TELA_GRAFICO;
      }
  }

   if(BTESQUERDA == HIGH){
    Serial.printf("botao esquerda high\n");
    Serial.println("Atualizando redes...");
    if(scanWifi())       // novo scan
        showListaRedes();  // mostra os novos dados
    telaAtual = TELA_LISTA;
    delay(300);
  }
}
