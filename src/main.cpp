#include <Arduino.h>

// ===== Pinos =====
#define POT_PIN     1
#define BOTAO_PIN   3
#define BUZZER_PIN  19

// Poe aqui os pinos dos LEDs que usares (1 a 10)
const int ledPins[] = {21};
const int NUM_LEDS = sizeof(ledPins) / sizeof(ledPins[0]);

// ===== Tempos (em minutos) =====
// Para uso real: PAUSA_CURTA = 5 e PAUSA_LONGA = 15
const int PAUSA_CURTA = 1;
const int PAUSA_LONGA = 2;   // de 4 em 4 sessoes

// Opcoes de foco no potenciometro: 1, 5, 10, 15 ... 60 min
const int opcoesFoco[] = {1, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60};
const int NUM_OPCOES = sizeof(opcoesFoco) / sizeof(opcoesFoco[0]);

const unsigned long MINUTO = 60000UL;

enum Estado { PARADO, FOCO, PAUSA };
Estado estado = PARADO;
bool pausado = false;

int focoMin = 1;
int sessoes = 0;
unsigned long duracao = 0;
long restante = 0;
unsigned long ultimoTick = 0;
unsigned long ultimoPrint = 0;

// ===== Botao =====
bool leituraAnterior = HIGH, estavel = HIGH, longoFeito = false;
unsigned long ultimaMudanca = 0, inicioPressao = 0;

// ===== Som =====
void bip(int freq, int ms) {
  tone(BUZZER_PIN, freq, ms);
  delay(ms + 20);
}

void somInicio()      { bip(1000, 80); bip(1500, 120); }
void somPausaManual() { bip(800, 60); }
void somReset()       { bip(400, 300); }

void somFimFoco() {
  int notas[] = {523, 659, 784, 1047};
  for (int r = 0; r < 2; r++) {
    for (int n : notas) bip(n, 150);
    delay(200);
  }
}

void somFimPausa() {
  for (int i = 0; i < 3; i++) { bip(1200, 100); delay(100); }
}

// ===== LEDs =====
void mostrarBarra(int n, bool piscaUltimo, bool piscaTodos, bool invertido) {
  bool fase = (millis() / 500) % 2;
  for (int i = 0; i < NUM_LEDS; i++) {
    int idx = invertido ? NUM_LEDS - 1 - i : i;
    bool aceso = i < n;
    if (aceso && piscaTodos) aceso = fase;
    if (aceso && piscaUltimo && i == n - 1) aceso = fase;
    digitalWrite(ledPins[idx], aceso ? HIGH : LOW);
  }
}

// ===== Potenciometro =====
int lerPot() {
  long soma = 0;
  for (int i = 0; i < 8; i++) soma += analogRead(POT_PIN);
  return soma / 8;
}

// ===== Logica =====
void iniciar(Estado e, int minutos) {
  estado = e;
  pausado = false;
  duracao = (unsigned long)minutos * MINUTO;
  restante = duracao;
  ultimoTick = millis();
}

void cliqueCurto() {
  if (estado == PARADO) {
    somInicio();
    iniciar(FOCO, focoMin);
    Serial.printf(">> FOCO iniciado: %d min\n", focoMin);
  } else {
    pausado = !pausado;
    ultimoTick = millis();
    somPausaManual();
    Serial.println(pausado ? ">> Pausado" : ">> Retomado");
  }
}

void cliqueLongo() {
  estado = PARADO;
  pausado = false;
  somReset();
  Serial.println(">> RESET");
}

void lerBotao() {
  bool r = digitalRead(BOTAO_PIN);
  if (r != leituraAnterior) {
    ultimaMudanca = millis();
    leituraAnterior = r;
  }
  if (millis() - ultimaMudanca > 30 && r != estavel) {
    estavel = r;
    if (estavel == LOW) {
      inicioPressao = millis();
      longoFeito = false;
    } else if (!longoFeito) {
      cliqueCurto();
    }
  }
  if (estavel == LOW && !longoFeito && millis() - inicioPressao > 1500) {
    longoFeito = true;
    cliqueLongo();
  }
}

void atualizarTempo() {
  if (estado == PARADO || pausado) return;

  unsigned long agora = millis();
  restante -= (agora - ultimoTick);
  ultimoTick = agora;

  if (restante > 0) return;

  if (estado == FOCO) {
    sessoes++;
    int p = (sessoes % 4 == 0) ? PAUSA_LONGA : PAUSA_CURTA;
    Serial.printf(">> FOCO terminado! Sessoes: %d. Pausa de %d min\n", sessoes, p);
    somFimFoco();
    iniciar(PAUSA, p);
  } else {
    Serial.println(">> PAUSA terminada! Carrega no botao para novo foco.");
    somFimPausa();
    estado = PARADO;
  }
}

void atualizarDisplay() {
  if (estado == PARADO) {
    int valor = lerPot();
    int idx = (valor * NUM_OPCOES) / 4096;
    if (idx >= NUM_OPCOES) idx = NUM_OPCOES - 1;
    int novo = opcoesFoco[idx];
    if (novo != focoMin) {
      focoMin = novo;
      Serial.printf("Tempo de foco: %d min\n", focoMin);
    }
    int n = (focoMin * NUM_LEDS + 59) / 60;
    if (n < 1) n = 1;
    mostrarBarra(n, false, false, false);
    return;
  }

  int n = (restante * NUM_LEDS + duracao - 1) / duracao;
  if (n < 1) n = 1;
  mostrarBarra(n, !pausado, pausado, estado == PAUSA);

  if (millis() - ultimoPrint >= 1000) {
    ultimoPrint = millis();
    long seg = restante / 1000;
    Serial.printf("%s %02ld:%02ld %s | sessoes: %d\n",
                  estado == FOCO ? "FOCO " : "PAUSA",
                  seg / 60, seg % 60,
                  pausado ? "(pausado)" : "", sessoes);
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < NUM_LEDS; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  pinMode(BOTAO_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  analogReadResolution(12);

  // Arranque: pisca o LED e da um bip
  for (int k = 0; k < 2; k++) {
    for (int i = 0; i < NUM_LEDS; i++) digitalWrite(ledPins[i], HIGH);
    delay(150);
    for (int i = 0; i < NUM_LEDS; i++) digitalWrite(ledPins[i], LOW);
    delay(150);
  }
  bip(1500, 80);

  Serial.println("=== Pomodoro ESP32-S3 ===");
  Serial.println("Potenciometro = tempo | Clique = iniciar/pausar | Clique longo = reset");
}

void loop() {
  lerBotao();
  atualizarTempo();
  atualizarDisplay();
}