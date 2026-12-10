// varreduras sem registrar o nome. Redes ocultas compartilham o mesmo identificador.
unsigned int hashSSID(String s)
{
    unsigned int h = 5381;
    for(unsigned int i = 0; i < s.length(); i++)
        h = ((h << 5) + h) + (unsigned char)s[i];
    return h & 0xFFFF;
}

// Executa uma unica varredura e preenche redes[] / totalRedes.
// Retorna false, sem alterar os dados anteriores, se a varredura falhar.
bool varrerRedes() {
    int n = WiFi.scanNetworks(false, true);

    if(n < 0)  // valor negativo indica erro (ex.: WIFI_SCAN_FAILED)
    {
        Serial.printf("Falha na varredura (codigo %d)\n", n);
        WiFi.scanDelete();
        return false;
    }

    redesEncontradas = n;   // [Serial]

    totalRedes = min(n, MAX_NETWORKS);

    for (int i = 0; i < totalRedes; i++) {
        redes[i].ssid = WiFi.SSID(i);
        if(redes[i].ssid == "")
            redes[i].ssid = "Rede Oculta";

        redes[i].rssi = WiFi.RSSI(i);
        redes[i].canal = WiFi.channel(i);
        redes[i].largura = (redes[i].canal <= 14) ? 20 : 80;
    }

    WiFi.scanDelete();
    return true;
}


// Executa NUM_VARREDURAS varreduras, analisa cada uma e consolida o resultado.
// Retorna true se ao menos uma varredura foi concluida.
bool scanWifi() {
    unsigned long inicio = millis();

    Serial.println("Iniciando varreduras Wi-Fi...");
    numExecucao++;
    Serial.printf("EXECUCAO numero=%d t_boot_ms=%lu\n", numExecucao, inicio);
    Serial.printf("PARAMETROS versao=%s fator=%d limiar_det=%d varreduras=%d canais=%d\n",
                  VERSAO, FATOR_REDES, LIMIAR_DETECCAO, NUM_VARREDURAS, NUM_CANAIS);
    clean_display();

    for(int c = 0; c < NUM_CANAIS; c++)
    {
        somaInterf[c] = 0;
        somaQtd[c] = 0;
        votos[c] = 0;
    }
    rodadasValidas = 0;

    for(int r = 1; r <= NUM_VARREDURAS; r++)
    {
        tft.drawCentreString("Varredura " + String(r) + "/" + String(NUM_VARREDURAS), centerX, 10, FONT_SIZE + 1);

        unsigned long tRodada = millis();   // [Serial]
        bool rodadaOk = varrerRedes();
        Serial.printf("VARREDURA rodada=%d ok=%d ms=%lu encontradas=%d\n", r, rodadaOk ? 1 : 0, millis() - tRodada, rodadaOk ? redesEncontradas : -1);

        if(rodadaOk)
        {
            rodadasValidas++;
            Serial.printf("--- Rodada %d/%d ---\n", r, NUM_VARREDURAS);
            Serial.printf("REDES encontradas=%d armazenadas=%d\n", redesEncontradas, totalRedes);
            for(int i = 0; i < totalRedes; i++)
                #if LOG_SSID
                  Serial.printf("REDE id=%04X canal=%d rssi=%d ssid=%s\n",
                  hashSSID(redes[i].ssid), redes[i].canal, redes[i].rssi, redes[i].ssid.c_str());
                #else
    Serial.printf("REDE id=%04X canal=%d rssi=%d\n",
                  hashSSID(redes[i].ssid), redes[i].canal, redes[i].rssi);
                #endif
            analisarEspectro();
        }
    }

    if(rodadasValidas == 0)  // todas as varreduras falharam
    {
        totalRedes = 0;
        clean_display();
        tft.drawCentreString("Falha na varredura", centerX, 100, FONT_SIZE + 1);
        tft.drawCentreString("Pressione o botao esquerdo", centerX, 130, FONT_SIZE);
        Serial.printf("RESULTADO versao=%s execucao=%d canal=0 score=0 ambiente=nenhum media_interf=0 votos=0 validas=0 falhas=%d tempo_ms=%lu\n", VERSAO, numExecucao, NUM_VARREDURAS, millis() - inicio);
        return false;
    }

    consolidarResultados();

    Serial.printf("Tempo total das %d varreduras: %lu ms\n", NUM_VARREDURAS, millis() - inicio);
    Serial.printf("RESULTADO versao=%s execucao=%d canal=%d score=%.2f ambiente=%s media_interf=%.2f votos=%d validas=%d falhas=%d tempo_ms=%lu\n",
                  VERSAO, numExecucao, melhorCanal, melhorScore, classificacaoAmbiente.c_str(), mediaAmbiente,
                  votos[melhorCanal - 1], rodadasValidas, NUM_VARREDURAS - rodadasValidas, millis() - inicio);
    return true;
}