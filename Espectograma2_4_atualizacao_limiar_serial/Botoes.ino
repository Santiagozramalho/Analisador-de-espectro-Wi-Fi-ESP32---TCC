int readbt_esq(){
    //Serial.printf("botao direita high\n");
    return digitalRead(BTESQUERDAPIN);
}

int readbt_dir(){
    //Serial.printf("botao esquerda high\n");
    return digitalRead(BTDIREITAPIN);
}
