float normalizaRSSI(int rssi)
{
    if(rssi < -90)
        rssi = -90;

    if(rssi > -30)
        rssi = -30;

    return (float)(rssi + 90) * 100.0 / 60.0;
}

// Classifica o ambiente a partir da interferencia media entre os canais
String classificar(float media)
{
    if(media < 20) return "Livre";
    if(media < 40) return "Leve";
    if(media < 60) return "Moderado";
    if(media < 80) return "Intenso";
    return "Saturado";
}

void inicializaCanais()
{
    for(int i=0;i<NUM_CANAIS;i++)
    {
        canais[i].canal = i+1;
        canais[i].interferencia = 0;
        canais[i].score = 0;
        canais[i].qtdRedes = 0;
        canais[i].recomendado = false;
    }
}

// Analisa a varredura atual (uma rodada) e acumula o resultado de cada canal
void analisarEspectro()
{
    // Limpa as informacoes dos canais
    inicializaCanais();

    // Analisa cada rede encontrada
    for(int i = 0; i < totalRedes; i++)
    {
        int canalRede = redes[i].canal;

        float intensidade = normalizaRSSI(redes[i].rssi);

        // Verifica todos os canais
        for(int c = 1; c <= NUM_CANAIS; c++)
        {
            int distancia = abs(c - canalRede);

            float peso = 0;

            switch(distancia)
            {
                case 0: peso = 1.00; break;
                case 1: peso = 0.70; break;
                case 2: peso = 0.35; break;
                case 3: peso = 0.10; break;
                default: peso = 0.0;
            }

            canais[c-1].interferencia += intensidade * peso;

            // So conta a rede se o sinal for forte o bastante para ser detectado (CCA)
            if(peso > 0 && redes[i].rssi >= LIMIAR_DETECCAO)
                canais[c-1].qtdRedes++;
        }
    }

    // Score de cada canal, melhor canal da rodada e interferencia media
    float melhorScoreRodada = 999999.0;
    int melhorCanalRodada = 1;
    float media = 0;

    Serial.print("Scores por canal:");
    for(int i = 0; i < NUM_CANAIS; i++)
    {
        canais[i].score = canais[i].interferencia + canais[i].qtdRedes * FATOR_REDES;

        media += canais[i].interferencia;

        if(canais[i].score < melhorScoreRodada)
        {
            melhorScoreRodada = canais[i].score;
            melhorCanalRodada = canais[i].canal;
        }

        // Acumula para a consolidacao
        somaInterf[i] += canais[i].interferencia;
        somaQtd[i]    += canais[i].qtdRedes;

        Serial.printf(" %.1f", canais[i].score);
    }
    Serial.println("");

    media /= NUM_CANAIS;
    votos[melhorCanalRodada - 1]++;

    Serial.printf("Rodada: melhor canal %d | score %.1f | ambiente %s\n",
                  melhorCanalRodada, melhorScoreRodada, classificar(media).c_str());
}

// Consolida as rodadas: media por canal e escolha do canal de menor score medio
void consolidarResultados()
{
    float media = 0;

    for(int i = 0; i < NUM_CANAIS; i++)
    {
        canais[i].interferencia = somaInterf[i] / rodadasValidas;
        canais[i].qtdRedes      = somaQtd[i] / rodadasValidas;
        canais[i].score         = canais[i].interferencia + canais[i].qtdRedes * FATOR_REDES;
        canais[i].recomendado   = false;

        media += canais[i].interferencia;
    }

    media /= NUM_CANAIS;
    mediaAmbiente = media;   // [Serial]

    melhorScore = 999999.0;
    melhorCanal = 1;

    for(int i = 0; i < NUM_CANAIS; i++)
    {
        if(canais[i].score < melhorScore)
        {
            melhorScore = canais[i].score;
            melhorCanal = canais[i].canal;
        }
    }

    canais[melhorCanal - 1].recomendado = true;

    classificacaoAmbiente = classificar(media);

    Serial.println("----------- ANALISE CONSOLIDADA -----------");

    for(int i = 0; i < NUM_CANAIS; i++)
    {
        Serial.printf(
            "Canal %2d  Int:%6.1f  Redes:%4.1f  Score:%6.1f  Melhor em:%d/%d\n",
            canais[i].canal,
            canais[i].interferencia,
            canais[i].qtdRedes,
            canais[i].score,
            votos[i],
            rodadasValidas
        );
    }

    Serial.println("-------------------------------------------");
    Serial.printf("Melhor canal : %d (melhor em %d de %d rodadas)\n", melhorCanal, votos[melhorCanal - 1], rodadasValidas);
    Serial.printf("Score medio  : %.1f\n", melhorScore);
    Serial.printf("Ambiente     : %s\n", classificacaoAmbiente.c_str());
}
