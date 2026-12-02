/*
 * ThermoFish - firmware do dispositivo (Arduino Uno/Nano ou ESP32).
 * Implementa docs/protocolo.md. NAO foi testado em placa fisica.
 *
 * Bibliotecas: OneWire e DallasTemperature.
 *
 * LIGACAO
 *   DS18B20   VDD -> 5V (Uno) ou 3V3 (ESP32); GND -> GND; DQ -> PINO_SENSOR,
 *             com resistor de 4,7 kohm entre DQ e VDD.
 *   Buzzer    (ativo) + -> PINO_BUZZER, - -> GND. Use transistor se consumir mais que 20 mA.
 *   LED       PINO_LED -> resistor 330 ohm -> LED -> GND.
 *   Porta     reed switch entre PINO_PORTA e GND (ima junto = fechado = LOW = porta fechada).
 *   Energia   fonte 5 V ligada NA MESMA TOMADA do freezer alimenta o LED de um optoacoplador
 *             PC817 (resistor 470 ohm em serie). Coletor -> PINO_ENERGIA, emissor -> GND.
 *             Com energia o transistor conduz e o pino fica LOW; sem energia (ou fio
 *             rompido) o pull-up leva a HIGH, ou seja, a falha e sempre detectada.
 *   Placa     alimentada por bateria/powerbank, NUNCA pela tomada monitorada, para
 *             continuar funcionando durante a queda.
 *
 * Os numeros dos pinos valem nas duas placas (no Uno, 18 = A4 e 19 = A5).
 */
#include <OneWire.h>
#include <DallasTemperature.h>
#include <stdlib.h>
#include <string.h>

const uint8_t PINO_SENSOR  = 4;
const uint8_t PINO_BUZZER  = 5;
const uint8_t PINO_LED     = 13;
const uint8_t PINO_ENERGIA = 18;
const uint8_t PINO_PORTA   = 19;

const unsigned long PERIODO_MS   = 1000;
const unsigned long CONVERSAO_MS = 750;   /* DS18B20 em 12 bits */
const unsigned long DEBOUNCE_MS  = 50;
const unsigned long PISCA_MS     = 250;
const size_t TAM_LINHA = 96;

OneWire barramento(PINO_SENSOR);
DallasTemperature sensor(&barramento);

/* Entrada digital com filtro de repique, sem bloquear. */
struct Entrada {
  uint8_t pino;
  bool estavel;
  bool ultima;
  unsigned long mudou;
};
Entrada porta = { PINO_PORTA, false, false, 0 };          /* true = aberta */
Entrada quedaEnergia = { PINO_ENERGIA, false, false, 0 }; /* true = sem energia */

float temperatura = 0.0f;
bool temperaturaValida = false;
bool convertendo = false;
unsigned long inicioConversao = 0;
unsigned long ultimoEnvio = 0;

bool alarme = false;
float faixaMin = -24.0f;
float faixaMax = -18.0f;

char linha[TAM_LINHA];
size_t tamanho = 0;
bool linhaLonga = false;

uint8_t calcularChecksum(const char *corpo, size_t n) {
  uint8_t x = 0;
  for (size_t i = 0; i < n; i++) x ^= (uint8_t)corpo[i];
  return x;
}

void enviar(const char *corpo) {
  char fim[5];
  snprintf(fim, sizeof fim, "*%02X", (unsigned)calcularChecksum(corpo, strlen(corpo)));
  Serial.print(corpo);
  Serial.print(fim);
  Serial.print('\n');
}

void enviarDados() {
  if (!temperaturaValida) {
    enviar("ERR,SENSOR");
    return;
  }
  char temp[12];
  char corpo[64];
  dtostrf(temperatura, 1, 2, temp);  /* o snprintf do AVR nao suporta %f */
  snprintf(corpo, sizeof corpo, "DATA,%lu,%s,%d,%d,%d", millis(), temp,
           alarme ? 1 : 0, porta.estavel ? 1 : 0, quedaEnergia.estavel ? 0 : 1);
  enviar(corpo);
}

/* Atualiza o filtro; devolve true quando o valor estavel muda. */
bool atualizarEntrada(Entrada &e) {
  bool atual = digitalRead(e.pino) == HIGH;
  if (atual != e.ultima) {
    e.ultima = atual;
    e.mudou = millis();
  }
  if (atual != e.estavel && millis() - e.mudou >= DEBOUNCE_MS) {
    e.estavel = atual;
    return true;
  }
  return false;
}

void iniciarEntrada(Entrada &e) {
  pinMode(e.pino, INPUT_PULLUP);
  e.estavel = e.ultima = (digitalRead(e.pino) == HIGH);
}

void atualizarSensor() {
  if (!convertendo) {
    sensor.requestTemperatures();   /* assincrono: nao espera a conversao */
    inicioConversao = millis();
    convertendo = true;
  } else if (millis() - inicioConversao >= CONVERSAO_MS) {
    float t = sensor.getTempCByIndex(0);
    /* -127 = desconectado; 85 = valor de power-on, anterior a primeira conversao */
    temperaturaValida = (t != DEVICE_DISCONNECTED_C) && (t != 85.0f);
    if (temperaturaValida) temperatura = t;
    convertendo = false;
  }
}

void comandoFaixa(char *args) {
  char *fimMin;
  char *fimMax;
  float mn = (float)strtod(args, &fimMin);
  if (fimMin == args || *fimMin != ',') { enviar("ERR,RANGE"); return; }
  float mx = (float)strtod(fimMin + 1, &fimMax);
  if (fimMax == fimMin + 1 || *fimMax != '\0' || !(mn < mx)) { enviar("ERR,RANGE"); return; }
  faixaMin = mn;
  faixaMax = mx;
  enviar("ACK,RANGE");
}

void tratarLinha(char *l) {
  size_t n = strlen(l);
  char *fim;
  if (n < 4 || l[n - 3] != '*') { enviar("ERR,CHECKSUM"); return; }
  unsigned long recebido = strtoul(l + n - 2, &fim, 16);
  if (*fim != '\0' || recebido != calcularChecksum(l, n - 3)) { enviar("ERR,CHECKSUM"); return; }
  l[n - 3] = '\0';

  if (strcmp(l, "GET") == 0) {
    enviarDados();
  } else if (strcmp(l, "PING") == 0) {
    enviar("PONG");
  } else if (strcmp(l, "ALARM,ON") == 0) {
    alarme = true;
    enviar("ACK,ALARM");
  } else if (strcmp(l, "ALARM,OFF") == 0) {
    alarme = false;
    enviar("ACK,ALARM");
  } else if (strncmp(l, "RANGE,", 6) == 0) {
    comandoFaixa(l + 6);
  } else {
    enviar("ERR,CMD");
  }
}

void lerSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n') {
      linha[tamanho] = '\0';
      if (linhaLonga) enviar("ERR,CHECKSUM");
      else if (tamanho > 0) tratarLinha(linha);
      tamanho = 0;
      linhaLonga = false;
    } else if (c != '\r') {
      if (tamanho < TAM_LINHA - 1) linha[tamanho++] = c;
      else linhaLonga = true;
    }
  }
}

void atualizarSaidas() {
  bool fora = temperaturaValida && (temperatura < faixaMin || temperatura > faixaMax);
  bool pisca = (millis() / PISCA_MS) % 2 == 0;
  digitalWrite(PINO_BUZZER, alarme ? HIGH : LOW);
  digitalWrite(PINO_LED, (alarme || (fora && pisca)) ? HIGH : LOW);
}

void setup() {
  Serial.begin(9600);
  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_LED, OUTPUT);
  iniciarEntrada(porta);
  iniciarEntrada(quedaEnergia);
  sensor.begin();
  sensor.setWaitForConversion(false);
  if (quedaEnergia.estavel) {       /* ja ligou sem energia na tomada */
    alarme = true;
    enviar("PWR,LOST");
  }
}

void loop() {
  lerSerial();
  atualizarEntrada(porta);
  if (atualizarEntrada(quedaEnergia)) {
    if (quedaEnergia.estavel) {
      alarme = true;                /* avisa no local mesmo que o PC esteja desligado */
      enviar("PWR,LOST");
    } else {
      enviar("PWR,OK");
    }
  }
  atualizarSensor();
  if (millis() - ultimoEnvio >= PERIODO_MS) {
    ultimoEnvio += PERIODO_MS;
    enviarDados();
  }
  atualizarSaidas();
}
