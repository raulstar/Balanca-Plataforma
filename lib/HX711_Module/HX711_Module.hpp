#pragma once

#include <Arduino.h>

/////////////////////////////////////////////////////////////////////////////
// CLASSE HX711
/////////////////////////////////////////////////////////////////////////////

class HX711
{
private:

    float offset;
    float sensorKnownWeight;
    int sensorId;
    float sensorScaleFactor;
    //static const float defaultKnownWeight[4];
    //static const float defaultScaleFactor[4];

public:

    HX711();
    HX711(int sensorSlot);

    void tare(float leituraAtual, int sensorSlot);

    float get_units(float leituraAtual);

    // Retorna false se a calibracao foi recusada e o fator anterior mantido.
    bool calibra(float leituraAtual, float known_weight);

    void setScale(float scale);
    float getScale();

    // Zero atual, em counts. A validacao de faixa fisica do pacote precisa
    // dele para saber onde comeca a plataforma.
    float getOffset();
};

extern int sensorIndex[4];
extern float novoFator[4];
extern float scale_factor;

// Indica se cada sensor ja recebeu uma tara valida desde o boot.
// Vive apenas em RAM: e sempre falso apos reiniciar.
extern bool sensorTarado[4];

// Indica se a leitura de cada sensor esta estavel (parada dentro da
// tolerancia pelo tempo minimo). Tara e calibracao exigem estabilidade.
extern bool sensorEstavel[4];

/////////////////////////////////////////////////////////////////////////////
// CLASSE SENSOR BALANCA
/////////////////////////////////////////////////////////////////////////////

class SensorBalanca
{
private:

    //////////////////////////////////////////////////////////////////////////
    // SERIAL
    //////////////////////////////////////////////////////////////////////////

    HardwareSerial *serial;
    String prefixo;

    //////////////////////////////////////////////////////////////////////////
    // BUFFER RX
    //////////////////////////////////////////////////////////////////////////

    char rxBuffer[32];

    uint8_t rxIndex = 0;

    //////////////////////////////////////////////////////////////////////////
    // BALANÇA
    //////////////////////////////////////////////////////////////////////////

    HX711 balanca;

    //////////////////////////////////////////////////////////////////////////
    // DADOS
    //////////////////////////////////////////////////////////////////////////

    float valorLido = 0.0f;

    float valorFiltrado = 0.0f;

    float pesoGramas = 0.0f;

    float pesoKg = 0.0f;
    int sensorIndex = 0;

    //////////////////////////////////////////////////////////////////////////
    // STATUS
    //////////////////////////////////////////////////////////////////////////

    bool ready = false;

    //////////////////////////////////////////////////////////////////////////
    // MONITORAMENTO DE CONEXAO
    //////////////////////////////////////////////////////////////////////////

    // Marca o instante do ultimo pacote valido recebido deste transmissor.
    // Zero significa que nenhum pacote chegou desde o boot.
    uint32_t ultimoPacoteMs = 0;

    // Instante da ultima leitura com checksum completo e valor aceito. E a
    // referencia para aproveitar fragmentos.
    uint32_t ultimaLeituraMs = 0;

    // Registra uma solicitacao de tara ou calibracao para quando a leitura
    // estabilizar. Retorna false se o sensor nao estiver ativo.
    bool agendar(uint8_t tipo, float peso);

    // Janela de tempo (ms) usada para decidir conectado/desconectado.
    //
    // Dimensionada sobre o ciclo de envio do transmissor (ver os blocos
    // INTERVALO ENTRE ENVIOS e MEDICAO DO TEMPO DE AR em transmissor
    // balanca/src/main.cpp): as duas plataformas dividem o mesmo canal em
    // ALOHA puro, com ~28% de perda por colisao, e o ciclo de envio de la se
    // ADAPTA ao tempo de ar que o modulo realmente tem -- de 220 ms (taxa no
    // ar alta) a 1400 ms (2,4 kbps).
    //
    // Este numero tem de cobrir o PIOR caso dessa faixa, porque a taxa
    // gravada nos modulos nao e conhecida. Declarar desconectado por engano
    // nao e inofensivo: o sensor sai da soma, e o peso no visor perde uma
    // plataforma inteira por um instante (alem de derrubar estavel() e
    // bloquear a tara).
    //
    // No caso lento (2,4 kbps: ciclo de 990 ms, 28% de perda, um quadro
    // recebido a cada ~1,4 s), a conta e quantas colisoes SEGUIDAS a janela
    // aguenta antes de abrir um vao maior que ela:
    //
    //      janela    perdas seguidas necessarias    1 falso negativo a cada
    //      3000 ms              3                        ~40 segundos
    //      5000 ms              5                        ~9 minutos
    //      8000 ms              8                        ~6,6 horas
    //
    // 8000 ms, entao. No caso rapido (ciclo de 312 ms) seriam 25 perdas
    // seguidas, ou seja, nunca. O preco e o oposto: um transmissor que morre
    // de verdade continua somando seu ultimo valor por ate 8 s antes de sair
    // da conta.
    uint32_t janelaConexaoMs = 8000;

public:

    //////////////////////////////////////////////////////////////////////////
    // CONSTRUTOR
    //////////////////////////////////////////////////////////////////////////

    SensorBalanca(HardwareSerial &porta, String prefixoSensor, int sensorSlot);

    //////////////////////////////////////////////////////////////////////////
    // LEITURA
    //////////////////////////////////////////////////////////////////////////

    bool leitura();

    bool processaString(String s);

    // Aproveita um pacote cortado DEPOIS do valor ("S1-24870*7"). Atualiza
    // apenas o peso exibido, e so quando o valor esta perto da ultima leitura
    // com checksum completo. Retorna false se o fragmento nao serve.
    bool processaFragmento(const String &s);

    //////////////////////////////////////////////////////////////////////////
    // STATUS
    //////////////////////////////////////////////////////////////////////////

    bool isReady();

    // Retorna 1 (true) se o transmissor enviou algum dado valido dentro da
    // janela de tempo, 0 (false) se ficou mudo por mais que a janela.
    bool conectado();

    // Retorna true quando as ultimas leituras ficaram dentro da tolerancia
    // pelo tempo minimo exigido. Detecta movimento sobre a plataforma.
    bool estavel();

    //////////////////////////////////////////////////////////////////////////
    // AGENDAMENTO
    //////////////////////////////////////////////////////////////////////////
    // Tara e calibracao pedidas com a leitura instavel ficam pendentes e sao
    // executadas assim que ela estabilizar, ou descartadas apos o prazo.

    // Ha solicitacao aguardando estabilidade.
    bool pendente();

    // Descarta a solicitacao pendente.
    void cancelarPendencia();

    // Verifica prazo e estabilidade, executando a solicitacao quando possivel.
    // Chamada automaticamente a cada leitura recebida.
    void processarPendencia();

    // Tempo (ms) desde o ultimo pacote valido. Retorna 0xFFFFFFFF se nunca
    // recebeu nada.
    uint32_t tempoDesdeUltimoPacote();

    void setJanelaConexao(uint32_t ms);
    uint32_t getJanelaConexao();

    //////////////////////////////////////////////////////////////////////////
    // DADOS
    //////////////////////////////////////////////////////////////////////////

    float getRaw();

    // Valor bruto da ultima leitura aceita: e ele que origina tara e calibracao.
    float getRawFiltrado();

    float getKg();

    float getGramas();

    //////////////////////////////////////////////////////////////////////////
    // TARA
    //////////////////////////////////////////////////////////////////////////

    bool tare();

    //////////////////////////////////////////////////////////////////////////
    // CALIBRAÇÃO
    //////////////////////////////////////////////////////////////////////////

    bool calibra(float pesoConhecido);

    void setScale(float scale);
    float getScale();
};
