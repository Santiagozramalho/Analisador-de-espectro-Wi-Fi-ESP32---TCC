// Transforma o canal wifi em uma posição na tela
int canalToX(float canal)
{
    return 20 + canal * 20;
}
// Converte RSSI em posição Y, limita valores mais fortes que -30 no topo e -80 na base
int rssiToY(int rssi)
{
    if(rssi < -80) rssi = -80;
    if(rssi > -30) rssi = -30;
    return map(rssi,-80,-30,210,30);
}

void clean_display(){
  Serial.printf("clean_display()\n");
  tft.fillScreen(TFT_WHITE);
  tft.setTextColor(TFT_BLACK, TFT_WHITE);
}

void graph(){
    Serial.printf("graph()\n");
    // Eixos do gráfico
    tft.drawLine(20, 20, 20, 225, TFT_BLACK); // Eixo Y
    tft.drawLine(10, 220, 300, 220, TFT_BLACK); // Eixo X

    // Labels do eixo Y (RSSI em dBm)
    tft.drawCentreString("dBm", 10, 15, FONT_SIZE);
    for (int rssi = -80, posY = 210; rssi <= -30; rssi += 5, posY -= 18) {
      tft.drawString(String(rssi), 0, posY, FONT_SIZE);
      // Linha de grade
      tft.drawLine(20, posY + 3, 220, posY + 3, TFT_LIGHTGREY);
    }

    // Labels do eixo X (Canais Wi-Fi)
    tft.drawCentreString("Canal", centerX, 230, FONT_SIZE);
    for (int canal = 1; canal <= NUM_CANAIS; canal++) {
      int posX = 20 + canal * 20;
        tft.drawCentreString(String(canal), posX, 223, FONT_SIZE);
    }
}


void showListaRedes() {
    Serial.println("Iniciando varredura Wi-Fi...");
    clean_display();
    //tft.drawCentreString("Analise concluida", centerX, 7, FONT_SIZE);

    int startY = 7;

    for (int i = 0; i < totalRedes; i++) {
        String displaySSID = String(i + 1) + ":" + redes[i].ssid + " | Sinal: " + String(redes[i].rssi) + " dBm | Canal: " + String(redes[i].canal) + " | " + String(redes[i].largura) + " MHz";
        //String displayInfo = "Sinal: " + String(redes[i].rssi) + " dBm | Canal: " + String(redes[i].canal) + " | " + String(redes[i].largura) + " MHz";

        tft.drawString(displaySSID, 5, startY, FONT_SIZE);
        //tft.drawString(displayInfo, 10, startY + LINE_HEIGHT, FONT_SIZE);

        startY += 1 * LINE_HEIGHT;
    }
}


void plot_wifi_graph() {
    Serial.println("plot_wifi_graph() \n");
    clean_display();
    graph();

    //Serial.println("Escaneando redes Wi-Fi...");
    //int n = WiFi.scanNetworks(false, true);
    //Serial.printf("%d redes encontradas.\n", n);

    //if (n == 0) {
      //  Serial.println("Nenhuma rede encontrada.");
        //tft.drawCentreString("Nenhuma rede WI-FI encontrada", centerX, 120, FONT_SIZE);
        //return;
    //}

    if(totalRedes == 0){
      tft.drawCentreString("Nenhuma rede encontrada",centerX,120,FONT_SIZE);
        return;
}
    int maxNetworks = totalRedes;
    int legendaX = 225;
    int legendaY = 15;

    for (int i = 0; i < maxNetworks; i++) {
        float canal = redes[i].canal;
        float larguraCanal;
        if(redes[i].largura == 20)
          larguraCanal = 2.0;
        else if(redes[i].largura == 40)
          larguraCanal = 2.0;
        else
          larguraCanal = 4.0;
        

        float x1 = canalToX(canal - larguraCanal);
        float x2 = canalToX(canal - larguraCanal/2);
        float x3 = canalToX(canal);
        float x4 = canalToX(canal + larguraCanal/2);
        float x5 = canalToX(canal + larguraCanal);
        int yBase = 220;
        int yTopo = rssiToY(redes[i].rssi);

        // Definir cor diferente para cada barra
        uint16_t cor;
        switch (i % 15) {
            case 0: cor = TFT_RED; break;
            case 1: cor = TFT_BLUE; break;
            case 2: cor = TFT_DARKCYAN; break;
            case 3: cor = TFT_DARKGREY; break;
            case 4: cor = TFT_ORANGE; break;
            case 5: cor = TFT_PURPLE; break;
            case 6: cor = TFT_BROWN; break;
            case 7: cor = TFT_PINK; break;
            case 8: cor = TFT_DARKGREEN; break;
            case 9: cor = TFT_VIOLET; break;
            case 10: cor = TFT_MAROON; break;
            case 11: cor = TFT_NAVY; break;
            case 12: cor = TFT_SKYBLUE; break;
            case 13: cor = TFT_MAGENTA; break;
            case 14: cor = TFT_OLIVE; break; 
        }

        tft.drawLine(x1,yBase,x2,(yBase+yTopo)/2,cor);
        tft.drawLine(x2,(yBase+yTopo)/2,x3,yTopo,cor);
        tft.drawLine(x3,yTopo,x4,(yBase+yTopo)/2,cor);
        tft.drawLine(x4,(yBase+yTopo)/2,x5,yBase,cor);
        for(int j=0;j<4;j++){
          tft.drawLine(x1,yBase-j,x2,(yBase+yTopo)/2-j,cor);
          tft.drawLine(x2,(yBase+yTopo)/2-j,x3,yTopo-j,cor);
          tft.drawLine(x3,yTopo-j,x4,(yBase+yTopo)/2-j,cor);
          tft.drawLine(x4,(yBase+yTopo)/2-j,x5,yBase-j,cor);
        }
        // Nome da rede
        tft.setTextColor(cor, TFT_WHITE);
        tft.drawString(redes[i].ssid,legendaX + 12,legendaY + i * 9,FONT_SIZE);
      }
    //WiFi.scanDelete();
    // Destacar o melhor canal
int x = canalToX(melhorCanal);

tft.fillTriangle(
    x, 22,
    x-5, 10,
    x+5, 10,
    TFT_GREEN
);

tft.drawFastVLine(x, 22, 190, TFT_GREEN);
int qualidade = constrain(100 - (int)(melhorScore / 2), 0, 100);

tft.setTextColor(TFT_BLACK, TFT_WHITE);
tft.drawString("Canal: " + String(melhorCanal), centerX - 70, 5, 2);
tft.drawString("Ambiente: " + classificacaoAmbiente, centerX - 70, 20, 2);
//tft.drawString(classificacaoAmbiente, centerX, 25, 2);
}